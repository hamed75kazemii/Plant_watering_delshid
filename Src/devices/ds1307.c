#include "devices/ds1307.h"

#include <stddef.h>

#include "drivers/i2c.h"

#define DS1307_ADDRESS          UINT8_C(0x68)
#define DS1307_REG_SECONDS      UINT8_C(0x00)
#define DS1307_TIME_REG_COUNT   7U

#define DS1307_SECONDS_CH       UINT8_C(0x80) /* clock halt */
#define DS1307_HOURS_12H        UINT8_C(0x40)
#define DS1307_HOURS_PM         UINT8_C(0x20)

static bool bcd_to_binary(uint8_t bcd, uint8_t *value)
{
    const uint8_t tens = (uint8_t)(bcd >> 4U);
    const uint8_t ones = (uint8_t)(bcd & 0x0FU);

    if ((tens > 9U) || (ones > 9U))
    {
        return false;
    }
    *value = (uint8_t)((tens * 10U) + ones);
    return true;
}

static uint8_t binary_to_bcd(uint8_t value)
{
    return (uint8_t)(((value / 10U) << 4U) | (value % 10U));
}

ds1307_status_t ds1307_get_time(datetime_t *out)
{
    uint8_t reg[DS1307_TIME_REG_COUNT];
    datetime_t dt = { 0 };
    uint8_t year;
    bool ok;

    if (out == NULL)
    {
        return DS1307_ERR_INVALID_TIME;
    }
    /* The chip latches all time registers at the START: one consistent set. */
    if (i2c_mem_read(DS1307_ADDRESS, DS1307_REG_SECONDS, reg, sizeof(reg)) != I2C_OK)
    {
        return DS1307_ERR_BUS;
    }
    if ((reg[0] & DS1307_SECONDS_CH) != 0U)
    {
        return DS1307_ERR_HALTED;
    }

    ok = bcd_to_binary(reg[0] & 0x7FU, &dt.second) &&
         bcd_to_binary(reg[1] & 0x7FU, &dt.minute) &&
         bcd_to_binary(reg[4] & 0x3FU, &dt.day) &&
         bcd_to_binary(reg[5] & 0x1FU, &dt.month) &&
         bcd_to_binary(reg[6], &year);

    if ((reg[2] & DS1307_HOURS_12H) != 0U)
    {
        /* 12-hour mode (set by other software): 12 AM = 0, 12 PM = 12. */
        uint8_t hour12 = 0U;

        ok = ok && bcd_to_binary(reg[2] & 0x1FU, &hour12) &&
             (hour12 >= 1U) && (hour12 <= 12U);
        dt.hour = (uint8_t)((hour12 % 12U) +
                            (((reg[2] & DS1307_HOURS_PM) != 0U) ? 12U : 0U));
    }
    else
    {
        ok = ok && bcd_to_binary(reg[2] & 0x3FU, &dt.hour);
    }
    if (!ok)
    {
        return DS1307_ERR_INVALID_TIME;
    }

    dt.year = (uint16_t)(DATETIME_YEAR_MIN + year);
    if (!datetime_is_valid(&dt))
    {
        return DS1307_ERR_INVALID_TIME;
    }
    /* Derived from the date instead of trusting the chip's free-running day counter. */
    dt.weekday = datetime_weekday_of(dt.year, dt.month, dt.day);
    *out = dt;
    return DS1307_OK;
}

ds1307_status_t ds1307_set_time(const datetime_t *time)
{
    uint8_t reg[DS1307_TIME_REG_COUNT];

    if (!datetime_is_valid(time))
    {
        return DS1307_ERR_INVALID_TIME;
    }

    reg[0] = binary_to_bcd(time->second);  /* CH = 0: oscillator running */
    reg[1] = binary_to_bcd(time->minute);
    reg[2] = binary_to_bcd(time->hour);    /* bit 6 = 0: 24-hour mode */
    reg[3] = (uint8_t)((uint8_t)datetime_weekday_of(time->year, time->month, time->day) + 1U);
    reg[4] = binary_to_bcd(time->day);
    reg[5] = binary_to_bcd(time->month);
    reg[6] = binary_to_bcd((uint8_t)(time->year - DATETIME_YEAR_MIN));

    if (i2c_mem_write(DS1307_ADDRESS, DS1307_REG_SECONDS, reg, sizeof(reg)) != I2C_OK)
    {
        return DS1307_ERR_BUS;
    }
    return DS1307_OK;
}
