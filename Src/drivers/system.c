#include "drivers/system.h"

void system_clock_init(void)
{
    SysTick->CTRL = 0U;
    RCC->CR |= RCC_CR_HSION;
    while ((RCC->CR & RCC_CR_HSIRDY) == 0U)
    {
        /* HSI must be ready before selecting it as the system clock. */
    }

    RCC->CFGR &= ~(uint32_t)RCC_CFGR_SW;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_HSI)
    {
        /* Wait until hardware confirms that HSI is the system clock. */
    }

    /* Restore /1 bus prescalers, then turn off unused clock sources. */
    RCC->CFGR = 0U;
    RCC->CR &= ~(uint32_t)(RCC_CR_HSEON | RCC_CR_CSSON | RCC_CR_PLLON);
    SystemCoreClockUpdate();
}

uint32_t system_pclk1_hz(void)
{
    /* PPRE1: 0xx = /1, 100 = /2, 101 = /4, 110 = /8, 111 = /16. */
    const uint32_t ppre1 = (RCC->CFGR & RCC_CFGR_PPRE1) >> RCC_CFGR_PPRE1_Pos;
    const uint32_t shift = ((ppre1 & 0x4U) != 0U) ? ((ppre1 & 0x3U) + 1U) : 0U;

    return SystemCoreClock >> shift;
}
