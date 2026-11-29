/**
 * @file    watering.h
 * @brief   Pump controller: timed runs with a hard upper limit.
 *
 * The run length is measured with the millisecond timebase, independent of
 * the RTC, so the pump always stops even if the clock chip fails mid-run.
 */
#ifndef APP_WATERING_H
#define APP_WATERING_H

#include <stdbool.h>
#include <stdint.h>

typedef enum
{
    WATERING_SOURCE_NONE = 0,
    WATERING_SOURCE_SCHEDULE,
    WATERING_SOURCE_MANUAL
} watering_source_t;

void watering_init(void);

/**
 * Start (or restart) a run. Durations above CONFIG_WATERING_MAX_DURATION_S
 * are shortened to that limit. Returns false for a zero duration or source.
 */
bool watering_start(watering_source_t source, uint32_t duration_s);
void watering_stop(void);

/** Call from the main loop; switches the pump off when the run is over. */
void watering_process(void);

bool watering_is_active(void);
watering_source_t watering_source(void);

#endif /* APP_WATERING_H */
