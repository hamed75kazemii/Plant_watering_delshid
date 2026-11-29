/**
 * @file    watering_schedule.c
 * @brief   THE WATERING PLAN - edit this table, rebuild, flash.
 *
 * One line per watering event:
 *
 *   { days, hour, minute, duration }
 *
 *   days      DAY_SAT | DAY_SUN | DAY_MON | DAY_TUE | DAY_WED | DAY_THU | DAY_FRI
 *             joined with '|', or one of DAYS_EVERY_DAY, DAYS_EVEN (Sat/Mon/Wed),
 *             DAYS_ODD (Sun/Tue/Thu).
 *   hour      0..23 (24-hour clock)
 *   minute    0..59
 *   duration  SECONDS(n) or MINUTES(n)
 *
 * Notes
 *   - Add as many lines as needed; several events per day are fine.
 *   - A single run is capped by CONFIG_WATERING_MAX_DURATION_S (app_config.h).
 *   - If the device is switched on in the middle of an event, it waters for
 *     the remaining part only.
 */
#include "config/watering_schedule.h"

const schedule_entry_t g_watering_schedule[] =
{
    /* days            hour  min  duration      */
    { DAYS_EVERY_DAY,   7,    0,  SECONDS(20) },
    { DAYS_EVERY_DAY,  19,    0,  SECONDS(20) },

    /* Examples:
    { DAY_SAT | DAY_TUE,  6,  30,  MINUTES(2)  },
    { DAY_FRI,           18,  15,  SECONDS(45) },
    */
};

const size_t g_watering_schedule_count =
    sizeof(g_watering_schedule) / sizeof(g_watering_schedule[0]);
