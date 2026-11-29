/**
 * @file    flash.h
 * @brief   Minimal internal Flash page erase / word program (STM32F1).
 *
 * Both calls block for the duration of the operation (tens of milliseconds
 * for an erase). Requires the HSI oscillator and the 1 ms timebase.
 */
#ifndef DRIVERS_FLASH_H
#define DRIVERS_FLASH_H

#include <stdbool.h>
#include <stdint.h>

/** Erase the page that contains `address`. */
bool flash_erase_page(uint32_t address);

/** Program one 32-bit word at an erased, word-aligned address and verify it. */
bool flash_program_word(uint32_t address, uint32_t value);

#endif /* DRIVERS_FLASH_H */
