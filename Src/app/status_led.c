#include "app/status_led.h"

#include <stdbool.h>

#include "bsp/board.h"
#include "config/app_config.h"

void status_led_update(status_led_pattern_t pattern, uint32_t now_ms)
{
#if CONFIG_STATUS_LED_ENABLE
    bool on;

    switch (pattern)
    {
        case STATUS_LED_WATERING:      on = true; break;
        case STATUS_LED_CLOCK_NOT_SET: on = (now_ms % 1000U) < 500U; break;
        case STATUS_LED_RTC_ERROR:     on = (now_ms % 200U) < 100U; break;
        case STATUS_LED_IDLE:
        default:                       on = (now_ms % 2000U) < 50U; break;
    }
    board_status_led_set(on);
#else
    (void)pattern;
    (void)now_ms;
#endif
}
