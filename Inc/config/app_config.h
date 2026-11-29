/**
 * @file    app_config.h
 * @brief   Application behaviour settings (timings, safety limits, features).
 *
 * This is one of the three files meant to be edited by hand:
 *   - Src/config/watering_schedule.c : WHEN to water and for HOW LONG
 *   - Inc/config/app_config.h        : behaviour and safety limits (this file)
 *   - Inc/config/board_config.h      : pins and electrical polarity
 */
#ifndef CONFIG_APP_CONFIG_H
#define CONFIG_APP_CONFIG_H

/* ------------------------------------------------------------------ Watering */

/** Pump run time started by a press of the test button, in seconds. */
#define CONFIG_MANUAL_WATERING_DURATION_S   10U

/**
 * Safety cap: the pump never runs longer than this in one go, whatever the
 * schedule or the button asks for. Longer requests are shortened to this.
 */
#define CONFIG_WATERING_MAX_DURATION_S      (30U * 60U)

/* -------------------------------------------------------------------- Button */

/** The button level must be stable this long before it is accepted. */
#define CONFIG_BUTTON_DEBOUNCE_MS           30U

/* --------------------------------------------------------------------- Clock */

/** How often the RTC chip is read. */
#define CONFIG_CLOCK_POLL_PERIOD_MS         250U

/** Consecutive failed RTC reads before the clock is reported as faulty. */
#define CONFIG_CLOCK_MAX_READ_FAILURES      3U

/**
 * 1: every newly built firmware sets the RTC once, on its first start, to the
 *    time of the computer that built it. Build and flash in one step.
 * 0: the firmware never writes the RTC time.
 */
#define CONFIG_RTC_SYNC_FROM_BUILD_TIME     1

/** Added to the build time to make up for the compile + flash delay. */
#define CONFIG_RTC_BUILD_TIME_OFFSET_S      10U

/* ------------------------------------------------------------------ Watchdog */

/** 1: a hung firmware is reset by the independent watchdog (pump goes off). */
#define CONFIG_WATCHDOG_ENABLE              1
#define CONFIG_WATCHDOG_TIMEOUT_MS          2000U

/* ---------------------------------------------------------------- Status LED */

/** 1: show the device state on the on-board LED (see app/status_led.h). */
#define CONFIG_STATUS_LED_ENABLE            1

#endif /* CONFIG_APP_CONFIG_H */
