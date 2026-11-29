/* GPIO driver and board layer against RAM-backed register mocks. */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "bsp/board.h"
#include "config/board_config.h"
#include "drivers/gpio.h"
#include "stm32f1xx.h"

RCC_TypeDef test_rcc;
GPIO_TypeDef test_gpio_a;
GPIO_TypeDef test_gpio_b;
GPIO_TypeDef test_gpio_c;

/* Real hardware transfers BSRR set/reset bits to ODR. */
static void apply_bsrr(GPIO_TypeDef *gpio)
{
    gpio->ODR = (gpio->ODR & ~(gpio->BSRR >> 16U)) |
                (gpio->BSRR & UINT32_C(0xFFFF));
    gpio->BSRR = 0U;
}

static bool pump_pin_is_high(void)
{
    apply_bsrr(&test_gpio_a);
    return (test_gpio_a.ODR & (UINT32_C(1) << BOARD_PUMP_PIN)) != 0U;
}

static void test_gpio_driver(void)
{
    gpio_config_t config = { GPIO_MODE_OUTPUT_OPEN_DRAIN, GPIO_SPEED_10_MHZ, true };

    memset(&test_gpio_b, 0, sizeof(test_gpio_b));
    memset(&test_gpio_c, 0, sizeof(test_gpio_c));
    test_gpio_b.CRH = UINT32_C(0x44444444);
    assert(gpio_init(GPIO_PORT_B, 15U, &config));
    assert(test_gpio_b.CRH == UINT32_C(0x54444444));
    assert(test_gpio_b.BSRR == (UINT32_C(1) << 15U));
    assert((test_rcc.APB2ENR & RCC_APB2ENR_IOPBEN) != 0U);

    config.mode = GPIO_MODE_INPUT_PULL_DOWN;
    assert(gpio_init(GPIO_PORT_C, 8U, &config));
    assert((test_gpio_c.CRH & 0xFU) == 8U);
    assert(test_gpio_c.BSRR == (UINT32_C(1) << 24U));
    config.mode = GPIO_MODE_INPUT_PULL_UP;
    config.initial_high = false;
    assert(gpio_init(GPIO_PORT_C, 8U, &config));
    assert(test_gpio_c.BSRR == (UINT32_C(1) << 8U));

    test_gpio_b.IDR = UINT32_C(1) << 15U;
    assert(gpio_read(GPIO_PORT_B, 15U));
    assert(!gpio_read(GPIO_PORT_B, 14U));

    const GPIO_TypeDef before = test_gpio_a;
    assert(!gpio_init(GPIO_PORT_A, 16U, &config));
    assert(!gpio_init((gpio_port_t)99, 0U, &config));
    assert(!gpio_init(GPIO_PORT_A, 0U, NULL));
    config.mode = (gpio_mode_t)99;
    assert(!gpio_init(GPIO_PORT_A, 0U, &config));
    config.mode = GPIO_MODE_OUTPUT_PUSH_PULL;
    config.speed = (gpio_speed_t)0;
    assert(!gpio_init(GPIO_PORT_A, 0U, &config));
    gpio_write(GPIO_PORT_A, 16U, true);
    gpio_toggle(GPIO_PORT_A, 16U);
    assert(memcmp(&before, &test_gpio_a, sizeof(before)) == 0);
}

static void test_board(void)
{
    const bool pump_on_level = (BOARD_PUMP_ACTIVE_HIGH != 0);
    const uint32_t button_mask = UINT32_C(1) << BOARD_BUTTON_PIN;

    memset(&test_gpio_a, 0, sizeof(test_gpio_a));
    memset(&test_gpio_b, 0, sizeof(test_gpio_b));
    memset(&test_gpio_c, 0, sizeof(test_gpio_c));
    test_gpio_a.CRL = UINT32_C(0x44444444);
    test_gpio_b.CRL = UINT32_C(0x44444444);
    test_gpio_c.CRH = UINT32_C(0x44444444);
    /* Worst case: the output latch holds the ON level before init. */
    test_gpio_a.ODR = pump_on_level ? (UINT32_C(1) << BOARD_PUMP_PIN) : 0U;

    assert(board_init());
    /* Pump pin: 2 MHz push-pull output, already at the OFF level. */
    assert(((test_gpio_a.CRL >> (BOARD_PUMP_PIN * 4U)) & 0xFU) == 0x2U);
    assert(pump_pin_is_high() == !pump_on_level);
    /* Button pin: input with pull resistor; LED pin: output. */
    assert(((test_gpio_b.CRL >> (BOARD_BUTTON_PIN * 4U)) & 0xFU) == 0x8U);
    assert(((test_gpio_c.CRH >> ((BOARD_LED_PIN - 8U) * 4U)) & 0xFU) == 0x2U);
    /* Other pins untouched. */
    assert((test_gpio_a.CRL | (0xFU << (BOARD_PUMP_PIN * 4U))) ==
           (UINT32_C(0x44444444) | (0xFU << (BOARD_PUMP_PIN * 4U))));

    board_pump_set(true);
    assert(pump_pin_is_high() == pump_on_level);
    board_pump_set(false);
    assert(pump_pin_is_high() == !pump_on_level);

    test_gpio_b.IDR = (BOARD_BUTTON_ACTIVE_LOW != 0) ? 0U : button_mask;
    assert(board_test_button_is_pressed());
    test_gpio_b.IDR = (BOARD_BUTTON_ACTIVE_LOW != 0) ? button_mask : 0U;
    assert(!board_test_button_is_pressed());
}

int main(void)
{
    test_gpio_driver();
    test_board();
    puts("GPIO and board tests passed");
    return 0;
}
