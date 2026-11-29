#ifndef SYSTEM_H
#define SYSTEM_H

#include "stm32f1xx.h"

/* Called from main after ST's CMSIS startup initializes the C runtime.
 * Select 8 MHz HSI, /1 bus prescalers, and update CMSIS SystemCoreClock. */
void system_clock_init(void);

/* APB1 peripheral clock (I2C1 and other APB1 peripherals), from RCC. */
uint32_t system_pclk1_hz(void);

#endif /* SYSTEM_H */
