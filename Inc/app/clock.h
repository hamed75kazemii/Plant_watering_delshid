/**
 * @file    clock.h
 * @brief   Wall-clock service on top of the RTC chip.
 *
 * The only module that talks to the RTC driver: to use another chip
 * (e.g. DS3231) replace the two ds1307_* calls in clock.c.
 */
#ifndef APP_CLOCK_H
#define APP_CLOCK_H

#include <stdbool.h>

#include "lib/datetime.h"

typedef enum
{
    CLOCK_STATE_OK = 0,
    CLOCK_STATE_NOT_SET,   /* RTC answers but holds no valid time (battery?) */
    CLOCK_STATE_RTC_ERROR  /* RTC not reachable on the I2C bus */
} clock_state_t;

void clock_init(void);

/** Call from the main loop; reads the RTC every CONFIG_CLOCK_POLL_PERIOD_MS. */
void clock_process(void);

clock_state_t clock_state(void);

/** Current time; returns false (and leaves *out alone) unless the state is OK. */
bool clock_get(datetime_t *out);

/** Set the RTC, e.g. from a future serial command or menu. */
bool clock_set(const datetime_t *time);

#endif /* APP_CLOCK_H */
