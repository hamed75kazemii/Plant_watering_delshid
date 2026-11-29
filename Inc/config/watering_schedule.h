/**
 * @file    watering_schedule.h
 * @brief   The watering plan. Edit the table in Src/config/watering_schedule.c.
 */
#ifndef CONFIG_WATERING_SCHEDULE_H
#define CONFIG_WATERING_SCHEDULE_H

#include <stddef.h>

#include "app/schedule.h"

extern const schedule_entry_t g_watering_schedule[];
extern const size_t g_watering_schedule_count;

#endif /* CONFIG_WATERING_SCHEDULE_H */
