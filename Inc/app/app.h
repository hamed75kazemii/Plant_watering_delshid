/**
 * @file    app.h
 * @brief   Application top level: ties the clock, schedule, button and pump
 *          together. New features get their own module and one call here.
 */
#ifndef APP_APP_H
#define APP_APP_H

/** Call once after the board, timebase and I2C bus are initialised. */
void app_init(void);

/** Call continuously from the main loop; never blocks for long. */
void app_process(void);

#endif /* APP_APP_H */
