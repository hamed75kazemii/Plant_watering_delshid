#include <assert.h>
#include <stdio.h>

#include "app/schedule.h"
#include "config/app_config.h"
#include "config/watering_schedule.h"

static datetime_t at(uint8_t day_of_nov_2026, uint8_t h, uint8_t mi, uint8_t s)
{
    datetime_t dt = { 2026, 11, day_of_nov_2026, h, mi, s, WEEKDAY_SUNDAY };
    dt.weekday = datetime_weekday_of(dt.year, dt.month, dt.day);
    return dt;
}

int main(void)
{
    /* 2026-11-28 is a Saturday, 29 a Sunday, 30 a Monday. */
    static const schedule_entry_t table[] =
    {
        { DAY_SUN | DAY_WED,  7, 30, SECONDS(20) },
        { DAYS_EVERY_DAY,    19,  0, MINUTES(2)  },
        { DAY_SAT,           23, 59, MINUTES(3)  },   /* crosses the week end */
        { 0,                  8,  0, SECONDS(10) },   /* invalid: no day */
        { DAY_MON,           24,  0, SECONDS(10) },   /* invalid: hour */
        { DAY_MON,            9,  0, 0 },             /* invalid: duration */
    };
    const size_t count = sizeof(table) / sizeof(table[0]);
    schedule_match_t match;
    datetime_t now;

    assert(schedule_entry_is_valid(&table[0]));
    assert(!schedule_entry_is_valid(&table[3]));
    assert(!schedule_entry_is_valid(&table[4]));
    assert(!schedule_entry_is_valid(&table[5]));
    assert(!schedule_entry_is_valid(NULL));

    /* Window edges of the Sunday 07:30:00 .. 07:30:19 event. */
    now = at(29, 7, 29, 59);
    assert(!schedule_find_active(table, count, &now, &match));
    now = at(29, 7, 30, 0);
    assert(schedule_find_active(table, count, &now, &match));
    assert((match.entry_index == 0U) && (match.start_day == WEEKDAY_SUNDAY) &&
           (match.remaining_s == 20U));
    now = at(29, 7, 30, 19);
    assert(schedule_find_active(table, count, &now, &match));
    assert(match.remaining_s == 1U);
    now = at(29, 7, 30, 20);
    assert(!schedule_find_active(table, count, &now, &match));

    /* Same time on a day that is not selected. */
    now = at(30, 7, 30, 5);
    assert(!schedule_find_active(table, count, &now, &match));

    /* Every-day event, entered in the middle. */
    now = at(30, 19, 1, 30);
    assert(schedule_find_active(table, count, &now, &match));
    assert((match.entry_index == 1U) && (match.start_day == WEEKDAY_MONDAY) &&
           (match.remaining_s == 30U));

    /* Saturday 23:59 + 3 min runs into Sunday: still the Saturday occurrence. */
    now = at(28, 23, 59, 30);
    assert(schedule_find_active(table, count, &now, &match));
    assert((match.entry_index == 2U) && (match.remaining_s == 150U));
    now = at(29, 0, 1, 0);
    assert(schedule_find_active(table, count, &now, &match));
    assert((match.entry_index == 2U) && (match.start_day == WEEKDAY_SATURDAY) &&
           (match.remaining_s == 60U));
    now = at(29, 0, 2, 0);
    assert(!schedule_find_active(table, count, &now, &match));

    /* Invalid entries never match; bad arguments are rejected. */
    now = at(30, 9, 0, 0);
    assert(!schedule_find_active(table, count, &now, &match));
    assert(!schedule_find_active(NULL, count, &now, &match));
    assert(!schedule_find_active(table, count, NULL, &match));
    now.month = 13;
    assert(!schedule_find_active(table, count, &now, &match));

    /* The real plan in Src/config/watering_schedule.c must be well formed. */
    assert(g_watering_schedule_count > 0U);
    for (size_t i = 0U; i < g_watering_schedule_count; ++i)
    {
        if (!schedule_entry_is_valid(&g_watering_schedule[i]))
        {
            printf("watering_schedule.c: line %u of the table is invalid\n",
                   (unsigned int)(i + 1U));
            return 1;
        }
        if (g_watering_schedule[i].duration_s > CONFIG_WATERING_MAX_DURATION_S)
        {
            printf("watering_schedule.c: line %u is longer than "
                   "CONFIG_WATERING_MAX_DURATION_S and would be cut short\n",
                   (unsigned int)(i + 1U));
            return 1;
        }
    }

    puts("Schedule tests passed (including the configured watering plan)");
    return 0;
}
