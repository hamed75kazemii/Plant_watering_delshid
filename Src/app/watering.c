#include "app/watering.h"

#include "bsp/board.h"
#include "config/app_config.h"
#include "drivers/timebase.h"

/* The run length in milliseconds must fit the 32-bit tick arithmetic. */
_Static_assert(CONFIG_WATERING_MAX_DURATION_S <= (UINT32_MAX / 1000U) / 2U,
               "CONFIG_WATERING_MAX_DURATION_S is too large");
_Static_assert(CONFIG_WATERING_MAX_DURATION_S >= 1U,
               "CONFIG_WATERING_MAX_DURATION_S must be at least one second");

static watering_source_t s_source;
static uint32_t s_started_ms;
static uint32_t s_duration_ms;

void watering_init(void)
{
    s_source = WATERING_SOURCE_NONE;
    board_pump_set(false);
}

bool watering_start(watering_source_t source, uint32_t duration_s)
{
    if ((source == WATERING_SOURCE_NONE) || (duration_s == 0U))
    {
        return false;
    }
    if (duration_s > CONFIG_WATERING_MAX_DURATION_S)
    {
        duration_s = CONFIG_WATERING_MAX_DURATION_S;
    }

    s_source = source;
    s_started_ms = timebase_millis();
    s_duration_ms = duration_s * 1000U;
    board_pump_set(true);
    return true;
}

void watering_stop(void)
{
    s_source = WATERING_SOURCE_NONE;
    board_pump_set(false);
}

void watering_process(void)
{
    /* Unsigned subtraction stays correct when the tick counter wraps. */
    if ((s_source != WATERING_SOURCE_NONE) &&
        ((uint32_t)(timebase_millis() - s_started_ms) >= s_duration_ms))
    {
        watering_stop();
    }
}

bool watering_is_active(void)
{
    return s_source != WATERING_SOURCE_NONE;
}

watering_source_t watering_source(void)
{
    return s_source;
}
