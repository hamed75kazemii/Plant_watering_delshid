#include <assert.h>
#include <stdio.h>

#include "drivers/system.h"

RCC_TypeDef test_rcc;
SysTick_Type test_systick;
SCB_Type test_scb;

int main(void)
{
    SystemInit();
    assert(test_scb.VTOR == FLASH_BASE);

    /* Mock a ready HSI and confirm that the board clock setup restores /1. */
    test_rcc.CR = RCC_CR_HSIRDY | RCC_CR_PLLON | RCC_CR_HSEON | RCC_CR_CSSON;
    test_rcc.CFGR = RCC_CFGR_HPRE_DIV2 | RCC_CFGR_PPRE1_DIV2;
    test_systick.CTRL = SysTick_CTRL_ENABLE_Msk;
    system_clock_init();
    assert((test_rcc.CR & RCC_CR_HSION) != 0U);
    assert((test_rcc.CR & (RCC_CR_PLLON | RCC_CR_HSEON | RCC_CR_CSSON)) == 0U);
    assert(test_rcc.CFGR == 0U);
    assert(test_systick.CTRL == 0U);
    assert(SystemCoreClock == 8000000U);

    /* ST's CMSIS implementation also reports PLL and AHB prescaler changes. */
    test_rcc.CFGR = RCC_CFGR_SWS_PLL | RCC_CFGR_PLLSRC |
                    RCC_CFGR_PLLMULL9 | RCC_CFGR_HPRE_DIV2;
    SystemCoreClockUpdate();
    assert(SystemCoreClock == 36000000U);

    puts("CMSIS system and clock tests passed");
    return 0;
}
