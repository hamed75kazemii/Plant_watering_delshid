#include "app/app.h"

#include <stdint.h>

#include "app/clock.h"
#include "app/schedule.h"
#include "app/status_led.h"
#include "app/watering.h"
#include "bsp/board.h"
#include "config/app_config.h"
#include "config/watering_schedule.h"
#include "drivers/timebase.h"
#include "lib/button.h"

#define OCCURRENCE_NONE UINT32_MAX

static button_t s_test_button;

/* The scheduled occurrence that has already been started (or cancelled),
 * so it is not started a second time while its window is still open. */
static uint32_t s_handled_occurrence;

/* Test button: press to water for a fixed time, press again to stop. */
static void handle_test_button(uint32_t now_ms)
{
    if (button_update(&s_test_button, board_test_button_is_pressed(), now_ms) !=
        BUTTON_EVENT_PRESSED)
    {
        return;
    }
    if (watering_is_active())
    {
        watering_stop();
    }
    else
    {
        (void)watering_start(WATERING_SOURCE_MANUAL, CONFIG_MANUAL_WATERING_DURATION_S);
    }
}

static void handle_schedule(void)
{
    datetime_t now;
    schedule_match_t match;
    uint32_t occurrence;

    /* Without a trustworthy clock nothing is started automatically. */
    if (!clock_get(&now))
    {
        return;
    }
    if (!schedule_find_active(g_watering_schedule, g_watering_schedule_count, &now, &match))
    {
        s_handled_occurrence = OCCURRENCE_NONE;
        return;
    }

    occurrence = ((uint32_t)match.entry_index * (uint32_t)WEEKDAY_COUNT) +
                 (uint32_t)match.start_day;
    if ((occurrence == s_handled_occurrence) || watering_is_active())
    {
        return;
    }
    s_handled_occurrence = occurrence;
    (void)watering_start(WATERING_SOURCE_SCHEDULE, match.remaining_s);
}

static void update_status_led(uint32_t now_ms)
{
    status_led_pattern_t pattern = STATUS_LED_IDLE;

    if (watering_is_active())
    {
        pattern = STATUS_LED_WATERING;
    }
    else if (clock_state() == CLOCK_STATE_NOT_SET)
    {
        pattern = STATUS_LED_CLOCK_NOT_SET;
    }
    else if (clock_state() == CLOCK_STATE_RTC_ERROR)
    {
        pattern = STATUS_LED_RTC_ERROR;
    }
    status_led_update(pattern, now_ms);
}

void app_init(void)
{
    const uint32_t now_ms = timebase_millis();

    s_handled_occurrence = OCCURRENCE_NONE;
    watering_init();
    button_init(&s_test_button, board_test_button_is_pressed(), now_ms,
                CONFIG_BUTTON_DEBOUNCE_MS);
    clock_init();
}

void app_process(void)
{
    const uint32_t now_ms = timebase_millis();

    clock_process();
    handle_test_button(now_ms);
    handle_schedule();
    watering_process();
    update_status_led(now_ms);
}
