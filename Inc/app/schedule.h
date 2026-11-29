/**
 * @file    schedule.h
 * @brief   Weekly watering schedule: table format and lookup.
 *
 * Pure logic: given a table and the current date/time it answers "is an
 * event running right now, and how much of it is left?". An event is a
 * window [start, start + duration), so the answer does not depend on having
 * seen the exact start second, and windows may cross midnight or the end of
 * the week.
 */
#ifndef APP_SCHEDULE_H
#define APP_SCHEDULE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "lib/datetime.h"

/* Day selection bits for schedule_entry_t.days; combine with '|'. */
#define DAY_SUN         (1U << WEEKDAY_SUNDAY)
#define DAY_MON         (1U << WEEKDAY_MONDAY)
#define DAY_TUE         (1U << WEEKDAY_TUESDAY)
#define DAY_WED         (1U << WEEKDAY_WEDNESDAY)
#define DAY_THU         (1U << WEEKDAY_THURSDAY)
#define DAY_FRI         (1U << WEEKDAY_FRIDAY)
#define DAY_SAT         (1U << WEEKDAY_SATURDAY)
#define DAYS_EVERY_DAY  (0x7FU)
#define DAYS_EVEN       (DAY_SAT | DAY_MON | DAY_WED)
#define DAYS_ODD        (DAY_SUN | DAY_TUE | DAY_THU)

/* Duration helpers for schedule_entry_t.duration_s. */
#define SECONDS(n)      ((uint32_t)(n))
#define MINUTES(n)      ((uint32_t)(n) * 60U)

typedef struct
{
    uint8_t days;        /* DAY_xxx bits */
    uint8_t hour;        /* 0..23 */
    uint8_t minute;      /* 0..59 */
    uint32_t duration_s; /* 1 .. one week - 1 */
} schedule_entry_t;

typedef struct
{
    size_t entry_index;   /* position in the table */
    weekday_t start_day;  /* day on which this occurrence started */
    uint32_t remaining_s; /* seconds left until the window closes */
} schedule_match_t;

bool schedule_entry_is_valid(const schedule_entry_t *entry);

/**
 * Find the event whose window contains `now`. Invalid entries are skipped.
 * If several overlap, the first one in the table wins.
 */
bool schedule_find_active(const schedule_entry_t *table, size_t count,
                          const datetime_t *now, schedule_match_t *match);

#endif /* APP_SCHEDULE_H */
