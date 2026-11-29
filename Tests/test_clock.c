/* Clock service with a fake RTC chip, fake Flash record and fake build time. */
#include <assert.h>
#include <stdio.h>

#include "app/build_info.h"
#include "app/clock.h"
#include "app/nvstore.h"
#include "config/app_config.h"
#include "devices/ds1307.h"
#include "drivers/timebase.h"

static uint32_t s_fake_ms;
static ds1307_status_t s_rtc_status;   /* result of reads */
static bool s_rtc_write_fails;
static datetime_t s_rtc_time;
static unsigned int s_rtc_sets;
static bool s_nv_valid;
static uint32_t s_nv_stamp;
static const datetime_t s_build = { 2026, 11, 29, 10, 19, 55, WEEKDAY_SUNDAY };

uint32_t timebase_millis(void) { return s_fake_ms; }

ds1307_status_t ds1307_get_time(datetime_t *out)
{
    if (s_rtc_status == DS1307_OK)
    {
        *out = s_rtc_time;
    }
    return s_rtc_status;
}

ds1307_status_t ds1307_set_time(const datetime_t *time)
{
    if (s_rtc_write_fails)
    {
        return DS1307_ERR_BUS;
    }
    s_rtc_time = *time;
    s_rtc_status = DS1307_OK; /* setting the time starts the oscillator */
    ++s_rtc_sets;
    return DS1307_OK;
}

bool build_info_datetime(datetime_t *out) { *out = s_build; return true; }
uint32_t build_info_stamp(void) { return datetime_to_seconds(&s_build); }

bool nvstore_get_synced_build(uint32_t *stamp)
{
    *stamp = s_nv_stamp;
    return s_nv_valid;
}

bool nvstore_set_synced_build(uint32_t stamp)
{
    s_nv_valid = true;
    s_nv_stamp = stamp;
    return true;
}

static void poll(void)
{
    s_fake_ms += CONFIG_CLOCK_POLL_PERIOD_MS;
    clock_process();
}

int main(void)
{
    datetime_t now;

    assert(CONFIG_RTC_SYNC_FROM_BUILD_TIME == 1);

    /* 1. Brand new board: RTC halted, nothing recorded -> set from build time. */
    s_rtc_status = DS1307_ERR_HALTED;
    clock_init();
    assert(s_rtc_sets == 1U);
    assert(clock_state() == CLOCK_STATE_OK);
    assert(clock_get(&now));
    assert(datetime_to_seconds(&now) ==
           datetime_to_seconds(&s_build) + CONFIG_RTC_BUILD_TIME_OFFSET_S);
    assert(now.weekday == WEEKDAY_SUNDAY);
    assert(s_nv_valid && (s_nv_stamp == build_info_stamp()));

    /* 2. Same firmware restarts later: the RTC is NOT overwritten. */
    s_rtc_time.hour = 15;
    clock_init();
    assert(s_rtc_sets == 1U);
    assert(clock_get(&now) && (now.hour == 15U));

    /* 3. No poll before the period elapsed; then the new time is picked up. */
    s_rtc_time.minute = 42;
    s_fake_ms += CONFIG_CLOCK_POLL_PERIOD_MS - 1U;
    clock_process();
    assert(clock_get(&now) && (now.minute != 42U));
    s_fake_ms += 1U;
    clock_process();
    assert(clock_get(&now) && (now.minute == 42U));

    /* 4. Short bus glitch: keep the last time; persistent fault: invalid. */
    s_rtc_status = DS1307_ERR_BUS;
    for (uint32_t i = 1U; i < CONFIG_CLOCK_MAX_READ_FAILURES; ++i)
    {
        poll();
        assert(clock_state() == CLOCK_STATE_OK);
    }
    poll();
    assert(clock_state() == CLOCK_STATE_RTC_ERROR);
    assert(!clock_get(&now));
    s_rtc_status = DS1307_OK;
    poll();
    assert(clock_state() == CLOCK_STATE_OK);

    /* 5. RTC battery died while off: same build must NOT reload its stale
     *    build time; the clock is reported as not set instead. */
    s_rtc_status = DS1307_ERR_HALTED;
    clock_init();
    assert(s_rtc_sets == 1U);
    assert(clock_state() == CLOCK_STATE_NOT_SET);
    assert(!clock_get(&now));

    /* 6. A newly flashed build (different stamp recorded) sets the RTC again. */
    s_nv_stamp -= 1U;
    clock_init();
    assert(s_rtc_sets == 2U);
    assert(clock_state() == CLOCK_STATE_OK);

    /* 7. Sync is due but the RTC is unreachable: retry until it works, and
     *    do not trust whatever old time a read might return meanwhile. */
    s_nv_valid = false;
    s_rtc_write_fails = true;
    clock_init();
    assert(clock_state() == CLOCK_STATE_RTC_ERROR);
    assert(!s_nv_valid);
    poll();
    assert(clock_state() == CLOCK_STATE_RTC_ERROR);
    s_rtc_write_fails = false;
    poll();
    assert((s_rtc_sets == 3U) && s_nv_valid);
    assert(clock_state() == CLOCK_STATE_OK);

    /* 8. Manual set. */
    now = s_build;
    now.hour = 20;
    assert(clock_set(&now));
    assert(clock_get(&now) && (now.hour == 20U));

    puts("Clock service tests passed");
    return 0;
}
