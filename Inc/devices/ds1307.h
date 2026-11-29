/**
 * @file    ds1307.h
 * @brief   DS1307 real-time clock (I2C address 0x68).
 *
 * The chip keeps time from its backup battery while the board is off.
 */
#ifndef DEVICES_DS1307_H
#define DEVICES_DS1307_H

#include "lib/datetime.h"

typedef enum
{
    DS1307_OK = 0,
    DS1307_ERR_BUS,          /* chip not answering: wiring, power, pull-ups */
    DS1307_ERR_HALTED,       /* oscillator stopped: time was never set or lost */
    DS1307_ERR_INVALID_TIME  /* registers do not hold a valid date/time */
} ds1307_status_t;

ds1307_status_t ds1307_get_time(datetime_t *out);

/** Set the time (24-hour mode) and start the oscillator. */
ds1307_status_t ds1307_set_time(const datetime_t *time);

#endif /* DEVICES_DS1307_H */
