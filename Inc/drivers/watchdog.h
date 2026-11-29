/**
 * @file    watchdog.h
 * @brief   Independent watchdog (IWDG, clocked by the internal LSI).
 *
 * Once started it cannot be stopped: watchdog_kick() must be called more
 * often than the timeout or the MCU resets. The LSI frequency varies from
 * 30 to 60 kHz, so the real timeout is between 0.67x and 1.33x the request.
 * The counter is frozen while a debugger halts the core.
 */
#ifndef DRIVERS_WATCHDOG_H
#define DRIVERS_WATCHDOG_H

#include <stdbool.h>
#include <stdint.h>

/** timeout_ms: 1..6500. Requires the 1 ms timebase. */
bool watchdog_init(uint32_t timeout_ms);
void watchdog_kick(void);

#endif /* DRIVERS_WATCHDOG_H */
