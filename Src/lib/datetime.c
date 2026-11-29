#include "lib/datetime.h"

#include <stddef.h>
#include <string.h>

/* 2000-01-01 was a Saturday. */
#define EPOCH_WEEKDAY ((uint32_t)WEEKDAY_SATURDAY)

static bool is_leap_year(uint16_t year)
{
    return ((year % 4U) == 0U) && (((year % 100U) != 0U) || ((year % 400U) == 0U));
}

static uint32_t days_in_year(uint16_t year)
{
    return is_leap_year(year) ? 366U : 365U;
}

uint8_t datetime_days_in_month(uint16_t year, uint8_t month)
{
    static const uint8_t days[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

    if ((month < 1U) || (month > 12U))
    {
        return 0U;
    }
    if ((month == 2U) && is_leap_year(year))
    {
        return 29U;
    }
    return days[month - 1U];
}

static bool date_is_valid(uint16_t year, uint8_t month, uint8_t day)
{
    return (year >= DATETIME_YEAR_MIN) && (year <= DATETIME_YEAR_MAX) &&
           (month >= 1U) && (month <= 12U) &&
           (day >= 1U) && (day <= datetime_days_in_month(year, month));
}

bool datetime_is_valid(const datetime_t *dt)
{
    return (dt != NULL) && date_is_valid(dt->year, dt->month, dt->day) &&
           (dt->hour <= 23U) && (dt->minute <= 59U) && (dt->second <= 59U);
}

/* Days from 2000-01-01 to the given (valid) date. */
static uint32_t days_since_epoch(uint16_t year, uint8_t month, uint8_t day)
{
    uint32_t days = 0U;

    for (uint16_t y = DATETIME_YEAR_MIN; y < year; ++y)
    {
        days += days_in_year(y);
    }
    for (uint8_t m = 1U; m < month; ++m)
    {
        days += datetime_days_in_month(year, m);
    }
    return days + (uint32_t)day - 1U;
}

weekday_t datetime_weekday_of(uint16_t year, uint8_t month, uint8_t day)
{
    if (!date_is_valid(year, month, day))
    {
        return WEEKDAY_SUNDAY;
    }
    return (weekday_t)((days_since_epoch(year, month, day) + EPOCH_WEEKDAY) % 7U);
}

uint32_t datetime_to_seconds(const datetime_t *dt)
{
    if (!datetime_is_valid(dt))
    {
        return 0U;
    }
    return (days_since_epoch(dt->year, dt->month, dt->day) * DATETIME_SECONDS_PER_DAY) +
           ((uint32_t)dt->hour * 3600U) + ((uint32_t)dt->minute * 60U) + dt->second;
}

bool datetime_from_seconds(uint32_t seconds, datetime_t *out)
{
    uint32_t days = seconds / DATETIME_SECONDS_PER_DAY;
    const uint32_t second_of_day = seconds % DATETIME_SECONDS_PER_DAY;
    const weekday_t weekday = (weekday_t)((days + EPOCH_WEEKDAY) % 7U);
    uint16_t year = DATETIME_YEAR_MIN;
    uint8_t month = 1U;

    if (out == NULL)
    {
        return false;
    }
    while (days >= days_in_year(year))
    {
        days -= days_in_year(year);
        ++year;
        if (year > DATETIME_YEAR_MAX)
        {
            return false;
        }
    }
    while (days >= datetime_days_in_month(year, month))
    {
        days -= datetime_days_in_month(year, month);
        ++month;
    }

    out->year = year;
    out->month = month;
    out->day = (uint8_t)(days + 1U);
    out->hour = (uint8_t)(second_of_day / 3600U);
    out->minute = (uint8_t)((second_of_day % 3600U) / 60U);
    out->second = (uint8_t)(second_of_day % 60U);
    out->weekday = weekday;
    return true;
}

uint32_t datetime_second_of_week(const datetime_t *dt)
{
    return ((uint32_t)dt->weekday * DATETIME_SECONDS_PER_DAY) +
           ((uint32_t)dt->hour * 3600U) + ((uint32_t)dt->minute * 60U) + dt->second;
}

/* Two characters, the first may be a space ("Nov  5 2026"). */
static bool parse_two_digits(const char *text, uint8_t *value)
{
    const char tens = (text[0] == ' ') ? '0' : text[0];

    if ((tens < '0') || (tens > '9') || (text[1] < '0') || (text[1] > '9'))
    {
        return false;
    }
    *value = (uint8_t)(((tens - '0') * 10) + (text[1] - '0'));
    return true;
}

bool datetime_parse_build_strings(const char *date, const char *time,
                                  datetime_t *out)
{
    static const char months[] = "JanFebMarAprMayJunJulAugSepOctNovDec";
    datetime_t dt = { 0 };
    uint8_t century;
    uint8_t year_in_century;

    if ((date == NULL) || (time == NULL) || (out == NULL) ||
        (strlen(date) != 11U) || (strlen(time) != 8U))
    {
        return false;
    }

    for (uint8_t m = 0U; m < 12U; ++m)
    {
        if (strncmp(date, &months[m * 3U], 3U) == 0)
        {
            dt.month = (uint8_t)(m + 1U);
            break;
        }
    }
    if ((dt.month == 0U) ||
        !parse_two_digits(&date[4], &dt.day) ||
        !parse_two_digits(&date[7], &century) ||
        !parse_two_digits(&date[9], &year_in_century) ||
        !parse_two_digits(&time[0], &dt.hour) ||
        !parse_two_digits(&time[3], &dt.minute) ||
        !parse_two_digits(&time[6], &dt.second))
    {
        return false;
    }
    dt.year = (uint16_t)((century * 100U) + year_in_century);
    if (!datetime_is_valid(&dt))
    {
        return false;
    }
    dt.weekday = datetime_weekday_of(dt.year, dt.month, dt.day);
    *out = dt;
    return true;
}
