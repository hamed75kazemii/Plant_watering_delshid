/**
 * @file    main.c
 * @brief   Start-up sequence and main loop of the plant watering controller.
 *
 * Layers (each one only uses the layers below it):
 *   app/      application logic      clock, schedule, watering, status LED
 *   devices/  external chips         DS1307 RTC
 *   bsp/      this board             pump, test button, LED
 *   drivers/  MCU peripherals        GPIO, I2C, Flash, watchdog, timebase
 *   lib/      hardware-free helpers  date/time arithmetic, button debounce
 *   config/   everything adjustable  schedule, timings, pins
 */
#include "app/app.h"
#include "bsp/board.h"
#include "config/app_config.h"
#include "config/board_config.h"
#include "drivers/i2c.h"
#include "drivers/system.h"
#include "drivers/timebase.h"
#include "drivers/watchdog.h"

int main(void)
{
    system_clock_init();
    if (!board_init() || !timebase_init(SystemCoreClock))
    {
        /* Configuration failure: stop here for debugger inspection. */
        for (;;)
        {
        }
    }

    /* A failure here shows up as an RTC error on the status LED. */
    (void)i2c_init(system_pclk1_hz(), BOARD_I2C_SPEED_HZ);

#if CONFIG_WATCHDOG_ENABLE
    (void)watchdog_init(CONFIG_WATCHDOG_TIMEOUT_MS);
#endif

    app_init();
    for (;;)
    {
        app_process();
#if CONFIG_WATCHDOG_ENABLE
        watchdog_kick();
#endif
        /* Sleep until the next interrupt; SysTick wakes the CPU every 1 ms. */
        __WFI();
    }
}
