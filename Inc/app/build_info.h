/**
 * @file    build_info.h
 * @brief   When this firmware was compiled (clock of the build computer).
 */
#ifndef APP_BUILD_INFO_H
#define APP_BUILD_INFO_H

#include <stdbool.h>
#include <stdint.h>

#include "lib/datetime.h"

/** Local date/time of the build; false if the compiler strings are unusable. */
bool build_info_datetime(datetime_t *out);

/** Identifies this build: its time in seconds since 2000, 0 if unknown. */
uint32_t build_info_stamp(void);

#endif /* APP_BUILD_INFO_H */
