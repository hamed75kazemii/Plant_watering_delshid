/* DS1307 driver against a simulated register file (fake I2C bus). */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "devices/ds1307.h"
#include "drivers/i2c.h"

static uint8_t s_registers[64];
static i2c_status_t s_bus_status;
static unsigned int s_writes;

i2c_status_t i2c_mem_read(uint8_t address7, uint8_t reg, uint8_t *data, size_t length)
{
    assert(address7 == 0x68U);
    assert(((size_t)reg + length) <= sizeof(s_registers));
    if (s_bus_status != I2C_OK)
    {
        return s_bus_status;
    }
    memcpy(data, &s_registers[reg], length);
    return I2C_OK;
}

i2c_status_t i2c_mem_write(uint8_t address7, uint8_t reg, const uint8_t *data, size_t length)
{
    assert(address7 == 0x68U);
    assert(((size_t)reg + length) <= sizeof(s_registers));
    if (s_bus_status != I2C_OK)
    {
        return s_bus_status;
    }
    memcpy(&s_registers[reg], data, length);
    ++s_writes;
    return I2C_OK;
}

static void load(uint8_t s, uint8_t mi, uint8_t h, uint8_t dow, uint8_t d, uint8_t mo, uint8_t y)
{
    const uint8_t values[7] = { s, mi, h, dow, d, mo, y };
    memcpy(s_registers, values, sizeof(values));
}

int main(void)
{
    datetime_t dt;
    const datetime_t set = { 2026, 11, 29, 10, 19, 58, WEEKDAY_MONDAY /* wrong on purpose */ };

    /* 24-hour mode: Sunday 2026-11-29 23:59:58. The chip's day register is ignored. */
    load(0x58, 0x59, 0x23, 0x05, 0x29, 0x11, 0x26);
    assert(ds1307_get_time(&dt) == DS1307_OK);
    assert((dt.year == 2026U) && (dt.month == 11U) && (dt.day == 29U) &&
           (dt.hour == 23U) && (dt.minute == 59U) && (dt.second == 58U) &&
           (dt.weekday == WEEKDAY_SUNDAY));

    /* 12-hour mode set by other software. */
    load(0x00, 0x30, 0x40 | 0x20 | 0x07, 1, 0x01, 0x01, 0x27); /* 07:30 PM */
    assert((ds1307_get_time(&dt) == DS1307_OK) && (dt.hour == 19U));
    load(0x00, 0x30, 0x40 | 0x12, 1, 0x01, 0x01, 0x27);        /* 12:30 AM */
    assert((ds1307_get_time(&dt) == DS1307_OK) && (dt.hour == 0U));
    load(0x00, 0x30, 0x40 | 0x20 | 0x12, 1, 0x01, 0x01, 0x27); /* 12:30 PM */
    assert((ds1307_get_time(&dt) == DS1307_OK) && (dt.hour == 12U));

    /* Oscillator halted (factory state / battery lost). */
    load(0x80, 0x00, 0x00, 1, 0x01, 0x01, 0x00);
    assert(ds1307_get_time(&dt) == DS1307_ERR_HALTED);

    /* Garbage contents. */
    load(0x7A, 0x00, 0x00, 1, 0x01, 0x01, 0x26);
    assert(ds1307_get_time(&dt) == DS1307_ERR_INVALID_TIME);
    load(0x00, 0x00, 0x00, 1, 0x31, 0x02, 0x26); /* 31 February */
    assert(ds1307_get_time(&dt) == DS1307_ERR_INVALID_TIME);
    load(0x00, 0x00, 0x24, 1, 0x01, 0x01, 0x26); /* hour 24 */
    assert(ds1307_get_time(&dt) == DS1307_ERR_INVALID_TIME);

    s_bus_status = I2C_ERR_NACK;
    assert(ds1307_get_time(&dt) == DS1307_ERR_BUS);
    assert(ds1307_set_time(&set) == DS1307_ERR_BUS);
    s_bus_status = I2C_OK;

    /* Set: BCD, clock-halt bit cleared, 24-hour mode, weekday from the date. */
    memset(s_registers, 0xFF, sizeof(s_registers));
    s_writes = 0U;
    assert(ds1307_set_time(&set) == DS1307_OK);
    assert(s_writes == 1U);
    assert((s_registers[0] == 0x58U) && (s_registers[1] == 0x19U) &&
           (s_registers[2] == 0x10U) && (s_registers[3] == 1U) &&
           (s_registers[4] == 0x29U) && (s_registers[5] == 0x11U) &&
           (s_registers[6] == 0x26U));
    assert(s_registers[7] == 0xFFU); /* control register untouched */
    assert(ds1307_get_time(&dt) == DS1307_OK);
    assert((dt.hour == 10U) && (dt.second == 58U) && (dt.weekday == WEEKDAY_SUNDAY));

    /* Invalid times are refused before touching the bus. */
    dt = set;
    dt.month = 13;
    assert(ds1307_set_time(&dt) == DS1307_ERR_INVALID_TIME);
    assert(ds1307_set_time(NULL) == DS1307_ERR_INVALID_TIME);
    assert(s_writes == 1U);

    puts("DS1307 tests passed");
    return 0;
}
