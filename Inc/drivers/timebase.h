#ifndef TIMEBASE_H
#define TIMEBASE_H

#include <stdbool.h>
#include <stdint.h>

/* Configure a 1 ms SysTick interrupt. Call once before starting the app,
 * with interrupts enabled and a fixed HCLK divisible by 1000. */
bool timebase_init(uint32_t core_clock_hz);
uint32_t timebase_millis(void);
void SysTick_Handler(void);

#endif /* TIMEBASE_H */
