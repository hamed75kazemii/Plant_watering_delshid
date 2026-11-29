#include "drivers/timebase.h"
#include "stm32f1xx.h"

static volatile uint32_t s_milliseconds;

bool timebase_init(uint32_t core_clock_hz)
{
    const uint32_t ticks_per_ms = core_clock_hz / 1000U;
    if ((ticks_per_ms == 0U) || ((core_clock_hz % 1000U) != 0U) ||
        ((ticks_per_ms - 1U) > SysTick_LOAD_RELOAD_Msk))
    {
        return false;
    }

    SysTick->CTRL = 0U;
    SCB->ICSR = SCB_ICSR_PENDSTCLR_Msk;
    s_milliseconds = 0U;
    SysTick->LOAD = ticks_per_ms - 1U;
    SysTick->VAL = 0U;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk |
                    SysTick_CTRL_TICKINT_Msk |
                    SysTick_CTRL_ENABLE_Msk;
    return true;
}

uint32_t timebase_millis(void)
{
    /* An aligned 32-bit load is atomic on Cortex-M3. */
    return s_milliseconds;
}

void SysTick_Handler(void)
{
    ++s_milliseconds;
}
