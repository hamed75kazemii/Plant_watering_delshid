/**
 * @file    i2c.h
 * @brief   Blocking I2C1 master (standard mode) with timeouts and recovery.
 *
 * Pins come from config/board_config.h. Every call returns within a few
 * tens of milliseconds even if the bus is stuck or the device is missing;
 * after a failure the bus is recovered so the next call can succeed.
 * Requires the 1 ms timebase to be running. Main-loop context only.
 */
#ifndef DRIVERS_I2C_H
#define DRIVERS_I2C_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum
{
    I2C_OK = 0,
    I2C_ERR_PARAM,
    I2C_ERR_NACK,      /* no device answered, or it refused a byte */
    I2C_ERR_BUS,       /* bus error or arbitration lost */
    I2C_ERR_TIMEOUT
} i2c_status_t;

/** pclk1_hz: APB1 clock (2..36 MHz). bus_hz: up to 100 kHz. */
bool i2c_init(uint32_t pclk1_hz, uint32_t bus_hz);

/** Write `length` bytes starting at device register `reg`. */
i2c_status_t i2c_mem_write(uint8_t address7, uint8_t reg,
                           const uint8_t *data, size_t length);

/** Read `length` (>= 1) bytes starting at device register `reg`. */
i2c_status_t i2c_mem_read(uint8_t address7, uint8_t reg,
                          uint8_t *data, size_t length);

#endif /* DRIVERS_I2C_H */
