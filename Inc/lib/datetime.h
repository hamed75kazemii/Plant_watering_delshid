/**
 * @file    datetime.h
 * @brief   Calendar date/time type and arithmetic (years 2000..2099).
 *
 * Pure logic with no hardware dependency.
 */
#ifndef LIB_DATETIME_H
#define LIB_DATETIME_H

#include <stdbool.h>
#include <stdint.h>

#define DATETIME_YEAR_MIN           2000U
#define DATETIME_YEAR_MAX           2099U
#define DATETIME_SECONDS_PER_DAY    UINT32_C(86400)
#define DATETIME_SECONDS_PER_WEEK   UINT32_C(604800)

typedef enum
{
    WEEKDAY_SUNDAY = 0,
    WEEKDAY_MONDAY,
    WEEKDAY_TUESDAY,
    WEEKDAY_WEDNESDAY,
    WEEKDAY_THURSDAY,
    WEEKDAY_FRIDAY,
    WEEKDAY_SATURDAY,
    WEEKDAY_COUNT
} weekday_t;

typedef struct
{
    uint16_t year;    /* 2000..2099 */
    uint8_t month;    /* 1..12 */
    uint8_t day;      /* 1..31 */
    uint8_t hour;     /* 0..23 */
    uint8_t minute;   /* 0..59 */
    uint8_t second;   /* 0..59 */
    weekday_t weekday;
} datetime_t;

uint8_t datetime_days_in_month(uint16_t year, uint8_t month);

/** Range check of every field except weekday. */
bool datetime_is_valid(const datetime_t *dt);

/** Day of week of a valid calendar date. */
weekday_t datetime_weekday_of(uint16_t year, uint8_t month, uint8_t day);

/** Seconds since 2000-01-01 00:00:00. The date must be valid. */
uint32_t datetime_to_seconds(const datetime_t *dt);

/** Inverse of datetime_to_seconds(); also fills in the weekday. */
bool datetime_from_seconds(uint32_t seconds, datetime_t *out);

/** Seconds since Sunday 00:00:00 of the current week (uses dt->weekday). */
uint32_t datetime_second_of_week(const datetime_t *dt);

/**
 * Parse the compiler's __DATE__ ("Nov 29 2026") and __TIME__ ("10:19:05")
 * strings. Returns false if they are malformed or out of range.
 */
bool datetime_parse_build_strings(const char *date, const char *time,
                                  datetime_t *out);

#endif /* LIB_DATETIME_H */
