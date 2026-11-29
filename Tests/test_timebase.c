#include <assert.h>
#include <stdio.h>

#include "drivers/system.h"
#include "drivers/timebase.h"
#include "stm32f1xx.h"

SysTick_Type test_systick;
SCB_Type test_scb;

int main(void)
{
    assert(!timebase_init(0U));
    assert(!timebase_init(999U));
    assert(!timebase_init(8000001U));
    assert(timebase_init(8000000U));
    assert(test_systick.LOAD == 7999U);
    assert(test_systick.VAL == 0U);
    assert(test_systick.CTRL == 7U);
    assert(test_scb.ICSR == SCB_ICSR_PENDSTCLR_Msk);
    assert(timebase_millis() == 0U);
    for (unsigned int i = 0U; i < 3000U; ++i)
    {
        SysTick_Handler();
    }
    assert(timebase_millis() == 3000U);
    puts("SysTick timebase tests passed");
    return 0;
}
