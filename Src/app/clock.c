#include "app/clock.h"

#include <stddef.h>

#include "app/build_info.h"
#include "app/nvstore.h"
#include "config/app_config.h"
#include "devices/ds1307.h"
#include "drivers/timebase.h"

static clock_state_t s_state;
static datetime_t s_now;
static uint32_t s_last_poll_ms;
static uint32_t s_read_failures;
static bool s_sync_pending;

#if CONFIG_RTC_SYNC_FROM_BUILD_TIME
/* A build that has not set the RTC yet does so once, to its own build time. */
static bool build_time_sync_is_due(void)
{
    const uint32_t this_build = build_info_stamp();
    uint32_t synced_build;

    return (this_build != 0U) &&
           (!nvstore_get_synced_build(&synced_build) || (synced_build != this_build));
}

static bool sync_from_build_time(void)
{
    datetime_t time;

    if (!build_info_datetime(&time) ||
        !datetime_from_seconds(datetime_to_seconds(&time) + CONFIG_RTC_BUILD_TIME_OFFSET_S,
                               &time))
    {
        return true; /* nothing usable to sync from: do not retry */
    }
    if (ds1307_set_time(&time) != DS1307_OK)
    {
        return false;
    }
    /* Recorded only after the RTC accepted the time, so a board whose RTC was
     * not connected yet is synced as soon as it is. Should this Flash write
     * ever fail, the sync simply runs again after the next reset. */
    (void)nvstore_set_synced_build(build_info_stamp());
    return true;
}
#endif

static void poll_rtc(void)
{
    datetime_t time;

#if CONFIG_RTC_SYNC_FROM_BUILD_TIME
    if (s_sync_pending)
    {
        s_sync_pending = !sync_from_build_time();
        if (s_sync_pending)
        {
            /* The RTC may still hold an old time: do not trust it yet. */
            s_state = CLOCK_STATE_RTC_ERROR;
            return;
        }
    }
#endif

    switch (ds1307_get_time(&time))
    {
        case DS1307_OK:
            s_now = time;
            s_read_failures = 0U;
            s_state = CLOCK_STATE_OK;
            break;

        case DS1307_ERR_HALTED:
        case DS1307_ERR_INVALID_TIME:
            s_read_failures = 0U;
            s_state = CLOCK_STATE_NOT_SET;
            break;

        case DS1307_ERR_BUS:
        default:
            /* Ride through a short glitch on the last good time. */
            if (s_read_failures < CONFIG_CLOCK_MAX_READ_FAILURES)
            {
                ++s_read_failures;
            }
            if ((s_read_failures >= CONFIG_CLOCK_MAX_READ_FAILURES) ||
                (s_state != CLOCK_STATE_OK))
            {
                s_state = CLOCK_STATE_RTC_ERROR;
            }
            break;
    }
}

void clock_init(void)
{
    s_state = CLOCK_STATE_RTC_ERROR;
    s_read_failures = 0U;
#if CONFIG_RTC_SYNC_FROM_BUILD_TIME
    s_sync_pending = build_time_sync_is_due();
#else
    s_sync_pending = false;
#endif
    s_last_poll_ms = timebase_millis();
    poll_rtc();
}

void clock_process(void)
{
    const uint32_t now_ms = timebase_millis();

    if ((uint32_t)(now_ms - s_last_poll_ms) >= CONFIG_CLOCK_POLL_PERIOD_MS)
    {
        s_last_poll_ms = now_ms;
        poll_rtc();
    }
}

clock_state_t clock_state(void)
{
    return s_state;
}

bool clock_get(datetime_t *out)
{
    if ((out == NULL) || (s_state != CLOCK_STATE_OK))
    {
        return false;
    }
    *out = s_now;
    return true;
}

bool clock_set(const datetime_t *time)
{
    if (ds1307_set_time(time) != DS1307_OK)
    {
        return false;
    }
    s_sync_pending = false;
    poll_rtc();
    return s_state == CLOCK_STATE_OK;
}
