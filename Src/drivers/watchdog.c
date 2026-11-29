#include "drivers/watchdog.h"

#include "drivers/timebase.h"
#include "stm32f1xx.h"

#define IWDG_KEY_RELOAD         UINT32_C(0xAAAA)
#define IWDG_KEY_ENABLE         UINT32_C(0xCCCC)
#define IWDG_KEY_WRITE_ACCESS   UINT32_C(0x5555)
#define IWDG_PRESCALER_DIV64    UINT32_C(4)
#define IWDG_LSI_NOMINAL_HZ     UINT32_C(40000)
#define IWDG_RELOAD_MAX         UINT32_C(0x0FFF)
#define IWDG_UPDATE_TIMEOUT_MS  50U

bool watchdog_init(uint32_t timeout_ms)
{
    /* Counter ticks at LSI / 64 = 625 Hz nominal (1.6 ms per tick). */
    const uint32_t reload = (timeout_ms * (IWDG_LSI_NOMINAL_HZ / 64U)) / 1000U;
    const uint32_t started_ms = timebase_millis();

    if ((reload == 0U) || (reload > IWDG_RELOAD_MAX))
    {
        return false;
    }

    /* Keep breakpoints usable: freeze the watchdog while the core is halted. */
    DBGMCU->CR |= DBGMCU_CR_DBG_IWDG_STOP;

    IWDG->KR = IWDG_KEY_ENABLE; /* also starts the LSI oscillator */
    IWDG->KR = IWDG_KEY_WRITE_ACCESS;
    IWDG->PR = IWDG_PRESCALER_DIV64;
    IWDG->RLR = reload;
    while (IWDG->SR != 0U)
    {
        if ((uint32_t)(timebase_millis() - started_ms) > IWDG_UPDATE_TIMEOUT_MS)
        {
            return false;
        }
    }
    IWDG->KR = IWDG_KEY_RELOAD;
    return true;
}

void watchdog_kick(void)
{
    IWDG->KR = IWDG_KEY_RELOAD;
}
