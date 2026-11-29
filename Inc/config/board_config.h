/**
 * @file    board_config.h
 * @brief   Pin assignment and electrical polarity of this board.
 *
 * Wiring (Blue Pill, STM32F103C8T6):
 *   PA0  -> 1k -> BC547 level shifter -> relay module IN -> 12 V pump
 *   PB0  -> test push button -> GND   (internal pull-up, pressed = LOW)
 *   PB6  -> DS1307 SCL   (I2C1, pull-ups are on the RTC module)
 *   PB7  -> DS1307 SDA
 *   PC13 -> on-board status LED (lit when the pin is LOW)
 */
#ifndef CONFIG_BOARD_CONFIG_H
#define CONFIG_BOARD_CONFIG_H

#include "drivers/gpio.h"

/* ---------------------------------------------------------------------- Pump */
#define BOARD_PUMP_PORT             GPIO_PORT_A
#define BOARD_PUMP_PIN              UINT8_C(0)

/**
 * Pin level that switches the pump ON.
 *
 * In the schematic the BC547 stage inverts the signal and the relay module
 * switches on with a HIGH input, so the pump runs when PA0 is LOW  ->  0.
 * If the pump runs when it should be off (and stops when it should run),
 * change this to 1. Nothing else needs to change.
 */
#define BOARD_PUMP_ACTIVE_HIGH      0

/* --------------------------------------------------------------- Test button */
#define BOARD_BUTTON_PORT           GPIO_PORT_B
#define BOARD_BUTTON_PIN            UINT8_C(0)
/** 1: button connects the pin to GND (internal pull-up is enabled). */
#define BOARD_BUTTON_ACTIVE_LOW     1

/* ---------------------------------------------------------------- Status LED */
#define BOARD_LED_PORT              GPIO_PORT_C
#define BOARD_LED_PIN               UINT8_C(13)
#define BOARD_LED_ACTIVE_HIGH       0

/* ----------------------------------------------------------------- I2C (RTC) */
/* I2C1 without remap is fixed to these pins by the MCU. */
#define BOARD_I2C_SCL_PORT          GPIO_PORT_B
#define BOARD_I2C_SCL_PIN           UINT8_C(6)
#define BOARD_I2C_SDA_PORT          GPIO_PORT_B
#define BOARD_I2C_SDA_PIN           UINT8_C(7)
#define BOARD_I2C_SPEED_HZ          UINT32_C(100000)

/* ------------------------------------------------------- Non-volatile storage */
/**
 * Last 1 KiB Flash page of the STM32F103C8 (64 KiB). It is kept out of the
 * program area by the FLASH length in STM32F103C8TX_FLASH.ld.
 */
#define BOARD_NVSTORE_PAGE_ADDRESS  UINT32_C(0x0800FC00)

#endif /* CONFIG_BOARD_CONFIG_H */
