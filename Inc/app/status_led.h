/**
 * @file    status_led.h
 * @brief   Device state on the on-board LED.
 *
 *   short flash every 2 s ... running normally, waiting for the next event
 *   on continuously ......... watering
 *   slow blink (1 Hz) ....... RTC time not set / battery empty -> no schedule
 *   fast blink (5 Hz) ....... RTC not answering (wiring, power) -> no schedule
 */
#ifndef APP_STATUS_LED_H
#define APP_STATUS_LED_H

#include <stdint.h>

typedef enum
{
    STATUS_LED_IDLE = 0,
    STATUS_LED_WATERING,
    STATUS_LED_CLOCK_NOT_SET,
    STATUS_LED_RTC_ERROR
} status_led_pattern_t;

void status_led_update(status_led_pattern_t pattern, uint32_t now_ms);

#endif /* APP_STATUS_LED_H */
