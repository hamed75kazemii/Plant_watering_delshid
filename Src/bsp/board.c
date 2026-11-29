#include "bsp/board.h"

#include "config/board_config.h"
#include "drivers/gpio.h"

/* Translate a logical state to a pin level for the given polarity. */
static bool level_for(bool active, bool active_high)
{
    return active == active_high;
}

bool board_init(void)
{
    const gpio_config_t pump_config =
    {
        .mode = GPIO_MODE_OUTPUT_PUSH_PULL,
        .speed = GPIO_SPEED_2_MHZ,
        /* Preloaded before the pin becomes an output: no pulse on the relay. */
        .initial_high = level_for(false, BOARD_PUMP_ACTIVE_HIGH != 0)
    };
    const gpio_config_t button_config =
    {
        .mode = (BOARD_BUTTON_ACTIVE_LOW != 0) ? GPIO_MODE_INPUT_PULL_UP
                                               : GPIO_MODE_INPUT_PULL_DOWN,
        .speed = GPIO_SPEED_2_MHZ,
        .initial_high = false
    };
    const gpio_config_t led_config =
    {
        .mode = GPIO_MODE_OUTPUT_PUSH_PULL,
        .speed = GPIO_SPEED_2_MHZ,
        .initial_high = level_for(false, BOARD_LED_ACTIVE_HIGH != 0)
    };

    return gpio_init(BOARD_PUMP_PORT, BOARD_PUMP_PIN, &pump_config) &&
           gpio_init(BOARD_BUTTON_PORT, BOARD_BUTTON_PIN, &button_config) &&
           gpio_init(BOARD_LED_PORT, BOARD_LED_PIN, &led_config);
}

void board_pump_set(bool on)
{
    gpio_write(BOARD_PUMP_PORT, BOARD_PUMP_PIN,
               level_for(on, BOARD_PUMP_ACTIVE_HIGH != 0));
}

bool board_test_button_is_pressed(void)
{
    const bool level = gpio_read(BOARD_BUTTON_PORT, BOARD_BUTTON_PIN);

    return level != (BOARD_BUTTON_ACTIVE_LOW != 0);
}

void board_status_led_set(bool on)
{
    gpio_write(BOARD_LED_PORT, BOARD_LED_PIN,
               level_for(on, BOARD_LED_ACTIVE_HIGH != 0));
}
