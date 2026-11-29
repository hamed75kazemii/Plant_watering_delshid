/*
 * Whole application logic (schedule + test button + pump controller) with a
 * fake board, fake clock and a fake millisecond counter.
 */
#include <assert.h>
#include <stdio.h>

#include "app/app.h"
#include "app/clock.h"
#include "app/watering.h"
#include "bsp/board.h"
#include "config/app_config.h"
#include "config/watering_schedule.h"
#include "drivers/timebase.h"

/* Test plan (replaces Src/config/watering_schedule.c). */
const schedule_entry_t g_watering_schedule[] =
{
    { DAYS_EVERY_DAY, 7, 0, SECONDS(20) },
    { DAY_SUN,       12, 0, MINUTES(90) },   /* longer than the safety cap */
};
const size_t g_watering_schedule_count = 2U;

static uint32_t s_ms;
static uint32_t s_time_s;          /* fake wall clock, seconds since 2000 */
static uint32_t s_subsecond_ms;
static clock_state_t s_clock_state;
static bool s_pump;
static bool s_button;
static bool s_led;
static unsigned int s_pump_starts;

uint32_t timebase_millis(void) { return s_ms; }
bool board_init(void) { return true; }
void board_pump_set(bool on)
{
    if (on && !s_pump)
    {
        ++s_pump_starts;
    }
    s_pump = on;
}
bool board_test_button_is_pressed(void) { return s_button; }
void board_status_led_set(bool on) { s_led = on; }
void clock_init(void) {}
void clock_process(void) {}
clock_state_t clock_state(void) { return s_clock_state; }
bool clock_get(datetime_t *out)
{
    return (s_clock_state == CLOCK_STATE_OK) && datetime_from_seconds(s_time_s, out);
}
bool clock_set(const datetime_t *time) { (void)time; return false; }

/* Advance both clocks together, running the main loop every 10 ms. */
static void run_ms(uint32_t duration_ms)
{
    for (uint32_t elapsed = 0U; elapsed < duration_ms; elapsed += 10U)
    {
        s_ms += 10U;
        s_subsecond_ms += 10U;
        if (s_subsecond_ms >= 1000U)
        {
            s_subsecond_ms = 0U;
            ++s_time_s;
        }
        app_process();
    }
}

static void set_time(uint8_t day_of_nov_2026, uint8_t h, uint8_t mi, uint8_t s)
{
    const datetime_t dt = { 2026, 11, day_of_nov_2026, h, mi, s, WEEKDAY_SUNDAY };
    s_time_s = datetime_to_seconds(&dt);
    s_subsecond_ms = 0U;
}

static void press_button(void)
{
    s_button = true;
    run_ms(100U);
    s_button = false;
    run_ms(100U);
}

int main(void)
{
    const uint32_t manual_ms = CONFIG_MANUAL_WATERING_DURATION_S * 1000U;

    /* --- Scheduled watering: starts at 07:00:00, lasts 20 s, once. */
    s_ms = UINT32_MAX - 5000U;          /* tick counter wraps during the test */
    s_clock_state = CLOCK_STATE_OK;
    set_time(30, 6, 59, 58);
    s_pump = true;                      /* app_init must switch it off */
    app_init();
    assert(!s_pump);
    run_ms(1500U);
    assert(!s_pump);
    run_ms(1000U);                      /* 07:00:00 reached */
    assert(s_pump && (watering_source() == WATERING_SOURCE_SCHEDULE));
    run_ms(19000U);
    assert(s_pump);
    run_ms(1500U);
    assert(!s_pump);
    run_ms(60000U);
    assert(!s_pump && (s_pump_starts == 1U));

    /* --- Test button: press = run for the manual time, then stop. */
    press_button();
    assert(s_pump && (watering_source() == WATERING_SOURCE_MANUAL));
    run_ms(manual_ms - 500U);
    assert(s_pump);
    run_ms(500U);
    assert(!s_pump);

    /* --- Test button again while running = stop immediately. */
    press_button();
    assert(s_pump);
    press_button();
    assert(!s_pump);

    /* --- Pressing the button during a scheduled run cancels that run and it
     *     is not restarted inside the same window. */
    set_time(30, 6, 59, 59);
    s_pump_starts = 0U;
    run_ms(2000U);
    assert(s_pump);
    press_button();
    assert(!s_pump);
    run_ms(30000U);
    assert(!s_pump && (s_pump_starts == 1U));

    /* --- Power-up in the middle of a window: only the rest is watered. */
    set_time(30, 7, 0, 12);
    app_init();
    run_ms(100U);
    assert(s_pump);
    run_ms(7000U);
    assert(s_pump);
    run_ms(1500U);
    assert(!s_pump);

    /* --- Clock not trustworthy: nothing starts automatically, the button
     *     still works. */
    s_clock_state = CLOCK_STATE_NOT_SET;
    set_time(30, 6, 59, 58);
    app_init();
    run_ms(10000U);
    assert(!s_pump);
    press_button();
    assert(s_pump);
    press_button();
    assert(!s_pump);
    s_clock_state = CLOCK_STATE_RTC_ERROR;
    run_ms(5000U);
    assert(!s_pump);

    /* --- RTC fails during a scheduled run: the pump still stops on time. */
    s_clock_state = CLOCK_STATE_OK;
    set_time(30, 6, 59, 59);
    app_init();
    run_ms(2000U);
    assert(s_pump);
    s_clock_state = CLOCK_STATE_RTC_ERROR;
    run_ms(18000U);
    assert(s_pump);
    run_ms(1500U);
    assert(!s_pump);

    /* --- A 90 minute event is cut at the safety cap and not restarted. */
    s_clock_state = CLOCK_STATE_OK;
    set_time(29, 11, 59, 59);           /* Sunday */
    app_init();
    s_pump_starts = 0U;
    run_ms(2000U);
    assert(s_pump);
    run_ms((CONFIG_WATERING_MAX_DURATION_S * 1000U) - 3000U);
    assert(s_pump);
    run_ms(3000U);
    assert(!s_pump);
    run_ms(10U * 60U * 1000U);
    assert(!s_pump && (s_pump_starts == 1U));

    /* --- Button held (or shorted) at power-up does nothing. */
    set_time(30, 10, 0, 0);
    s_button = true;
    app_init();
    run_ms(5000U);
    assert(!s_pump);
    s_button = false;
    run_ms(200U);
    assert(!s_pump);

    /* --- Status LED: solid while watering. */
    press_button();
    assert(s_pump && s_led);
    press_button();

    puts("Application tests passed");
    return 0;
}
