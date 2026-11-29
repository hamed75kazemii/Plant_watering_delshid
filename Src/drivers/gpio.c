#include "drivers/gpio.h"
#include "stm32f1xx.h"
#include <stddef.h>

static GPIO_TypeDef *gpio_registers(gpio_port_t port)
{
    switch (port)
    {
        case GPIO_PORT_A: return GPIOA;
        case GPIO_PORT_B: return GPIOB;
        case GPIO_PORT_C: return GPIOC;
        default: return NULL;
    }
}

bool gpio_init(gpio_port_t port, uint8_t pin, const gpio_config_t *config)
{
    GPIO_TypeDef *const gpio = gpio_registers(port);
    uint32_t configuration;
    bool preload_high;

    if ((gpio == NULL) || (pin > 15U) || (config == NULL))
    {
        return false;
    }

    preload_high = config->initial_high;
    switch (config->mode)
    {
        case GPIO_MODE_ANALOG: configuration = 0x0U; break;
        case GPIO_MODE_INPUT_FLOATING: configuration = GPIO_CRL_CNF0_0; break;
        case GPIO_MODE_INPUT_PULL_UP:
            configuration = GPIO_CRL_CNF0_1;
            preload_high = true;
            break;
        case GPIO_MODE_INPUT_PULL_DOWN:
            configuration = GPIO_CRL_CNF0_1;
            preload_high = false;
            break;
        case GPIO_MODE_OUTPUT_PUSH_PULL: configuration = 0x0U; break;
        case GPIO_MODE_OUTPUT_OPEN_DRAIN: configuration = GPIO_CRL_CNF0_0; break;
        case GPIO_MODE_AF_PUSH_PULL: configuration = GPIO_CRL_CNF0_1; break;
        case GPIO_MODE_AF_OPEN_DRAIN: configuration = GPIO_CRL_CNF0; break;
        default: return false;
    }

    if (config->mode >= GPIO_MODE_OUTPUT_PUSH_PULL)
    {
        if ((config->speed != GPIO_SPEED_2_MHZ) &&
            (config->speed != GPIO_SPEED_10_MHZ) &&
            (config->speed != GPIO_SPEED_50_MHZ))
        {
            return false;
        }
        configuration |= (uint32_t)config->speed;
    }

    const uint32_t clock_mask = (uint32_t)RCC_APB2ENR_IOPAEN << (uint32_t)port;
    RCC->APB2ENR |= clock_mask;
    /* Read back the enable register before accessing the peripheral. */
    (void)RCC->APB2ENR;

    /* BSRR avoids modifying other pins and preloads the output/pull latch. */
    gpio_write(port, pin, preload_high);
    const uint32_t shift = ((uint32_t)pin % 8U) * 4U;
    volatile uint32_t *const control = (pin < 8U) ? &gpio->CRL : &gpio->CRH;
    *control = (*control & ~((uint32_t)(GPIO_CRL_MODE0 | GPIO_CRL_CNF0) << shift)) |
               (configuration << shift);

    return true;
}

void gpio_write(gpio_port_t port, uint8_t pin, bool high)
{
    GPIO_TypeDef *const gpio = gpio_registers(port);
    if ((gpio != NULL) && (pin <= 15U))
    {
        const uint32_t mask = UINT32_C(1) << pin;
        gpio->BSRR = high ? mask : (mask << GPIO_BSRR_BR0_Pos);
    }
}

bool gpio_read(gpio_port_t port, uint8_t pin)
{
    GPIO_TypeDef *const gpio = gpio_registers(port);
    if ((gpio == NULL) || (pin > 15U))
    {
        return false;
    }
    return (gpio->IDR & (UINT32_C(1) << pin)) != 0U;
}

void gpio_toggle(gpio_port_t port, uint8_t pin)
{
    GPIO_TypeDef *const gpio = gpio_registers(port);
    if ((gpio != NULL) && (pin <= 15U))
    {
        const bool currently_high = (gpio->ODR & (UINT32_C(1) << pin)) != 0U;
        gpio_write(port, pin, !currently_high);
    }
}
