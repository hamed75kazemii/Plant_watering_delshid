/**
 * @file    nvstore.h
 * @brief   Tiny non-volatile record kept in the MCU's own Flash.
 *
 * Remembers which firmware build has already set the RTC, so the clock is
 * written exactly once per build. It lives in the MCU (not in the RTC's
 * battery-backed RAM) on purpose: if the RTC battery dies, the firmware must
 * not mistake that for a fresh install and reload a stale build time.
 */
#ifndef APP_NVSTORE_H
#define APP_NVSTORE_H

#include <stdbool.h>
#include <stdint.h>

/** Stamp of the build that last set the RTC; false if none is stored. */
bool nvstore_get_synced_build(uint32_t *stamp);
bool nvstore_set_synced_build(uint32_t stamp);

#endif /* APP_NVSTORE_H */
