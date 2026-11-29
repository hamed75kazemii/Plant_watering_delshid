/**
 * @file    board.h
 * @brief   Board support: named access to the pump, test button and LED.
 *
 * Upper layers speak in terms of "pump on" / "button pressed"; pin numbers
 * and active levels live only in config/board_config.h.
 */
#ifndef BSP_BOARD_H
#define BSP_BOARD_H

#include <stdbool.h>

/** Configure all board pins. The pump output starts in its OFF level. */
bool board_init(void);

void board_pump_set(bool on);
bool board_test_button_is_pressed(void);
void board_status_led_set(bool on);

#endif /* BSP_BOARD_H */
