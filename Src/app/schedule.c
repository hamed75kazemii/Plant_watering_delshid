#include "app/schedule.h"

bool schedule_entry_is_valid(const schedule_entry_t *entry)
{
    return (entry != NULL) &&
           ((entry->days & DAYS_EVERY_DAY) != 0U) &&
           (entry->hour <= 23U) && (entry->minute <= 59U) &&
           (entry->duration_s >= 1U) &&
           (entry->duration_s < DATETIME_SECONDS_PER_WEEK);
}

bool schedule_find_active(const schedule_entry_t *table, size_t count,
                          const datetime_t *now, schedule_match_t *match)
{
    uint32_t now_s;

    if ((table == NULL) || (match == NULL) || !datetime_is_valid(now) ||
        ((unsigned int)now->weekday >= (unsigned int)WEEKDAY_COUNT))
    {
        return false;
    }
    now_s = datetime_second_of_week(now);

    for (size_t i = 0U; i < count; ++i)
    {
        const schedule_entry_t *const entry = &table[i];

        if (!schedule_entry_is_valid(entry))
        {
            continue;
        }
        for (uint32_t day = 0U; day < (uint32_t)WEEKDAY_COUNT; ++day)
        {
            uint32_t start_s;
            uint32_t elapsed_s;

            if ((entry->days & (1U << day)) == 0U)
            {
                continue;
            }
            start_s = (day * DATETIME_SECONDS_PER_DAY) +
                      ((uint32_t)entry->hour * 3600U) + ((uint32_t)entry->minute * 60U);
            /* Modulo one week, so a window may run past Saturday midnight. */
            elapsed_s = (now_s + DATETIME_SECONDS_PER_WEEK - start_s) %
                        DATETIME_SECONDS_PER_WEEK;
            if (elapsed_s < entry->duration_s)
            {
                match->entry_index = i;
                match->start_day = (weekday_t)day;
                match->remaining_s = entry->duration_s - elapsed_s;
                return true;
            }
        }
    }
    return false;
}
