#ifndef GPIO_H
#define GPIO_H

#include <stdbool.h>
#include <stdint.h>

typedef enum
{
    GPIO_PORT_A = 0,
    GPIO_PORT_B,
    GPIO_PORT_C
} gpio_port_t;

typedef enum
{
    GPIO_MODE_ANALOG = 0,
    GPIO_MODE_INPUT_FLOATING,
    GPIO_MODE_INPUT_PULL_UP,
    GPIO_MODE_INPUT_PULL_DOWN,
    GPIO_MODE_OUTPUT_PUSH_PULL,
    GPIO_MODE_OUTPUT_OPEN_DRAIN,
    GPIO_MODE_AF_PUSH_PULL,
    GPIO_MODE_AF_OPEN_DRAIN
} gpio_mode_t;

/* These values correspond to the STM32F1 MODE[1:0] field. */
typedef enum
{
    GPIO_SPEED_10_MHZ = 1,
    GPIO_SPEED_2_MHZ = 2,
    GPIO_SPEED_50_MHZ = 3
} gpio_speed_t;

typedef struct
{
    gpio_mode_t mode;
    gpio_speed_t speed; /* Used only for output/alternate-function modes. */
    bool initial_high; /* Preloaded before enabling an output. */
} gpio_config_t;

/* Pin arguments are pin numbers (0..15), not masks. Invalid ports/pins
 * are rejected. Call init during startup; serialize runtime reconfiguration.
 * Check the package pinout before using a pin, especially PC13..PC15. */
bool gpio_init(gpio_port_t port, uint8_t pin, const gpio_config_t *config);
void gpio_write(gpio_port_t port, uint8_t pin, bool high);
bool gpio_read(gpio_port_t port, uint8_t pin);

/* Toggle has a read/write sequence: use one owner per output pin. */
void gpio_toggle(gpio_port_t port, uint8_t pin);

#endif /* GPIO_H */
