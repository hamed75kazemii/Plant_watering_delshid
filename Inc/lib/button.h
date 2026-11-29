/**
 * @file    button.h
 * @brief   Debounced push button, polled from the main loop.
 *
 * Hardware independent: the caller passes in the raw "is pressed" level, so
 * one instance per physical button can be created anywhere.
 */
#ifndef LIB_BUTTON_H
#define LIB_BUTTON_H

#include <stdbool.h>
#include <stdint.h>

typedef enum
{
    BUTTON_EVENT_NONE = 0,
    BUTTON_EVENT_PRESSED,
    BUTTON_EVENT_RELEASED
} button_event_t;

typedef struct
{
    bool pressed;               /* debounced state */
    bool candidate;             /* last raw level */
    uint32_t candidate_since_ms;
    uint32_t debounce_ms;
} button_t;

/**
 * Start from the current raw level without reporting an event, so a button
 * that is held (or shorted) at power-up does not trigger anything.
 */
void button_init(button_t *button, bool raw_pressed, uint32_t now_ms,
                 uint32_t debounce_ms);

/** Feed the raw level; returns an event once per debounced edge. */
button_event_t button_update(button_t *button, bool raw_pressed, uint32_t now_ms);

bool button_is_pressed(const button_t *button);

#endif /* LIB_BUTTON_H */
