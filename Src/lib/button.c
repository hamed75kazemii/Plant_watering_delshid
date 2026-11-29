#include "lib/button.h"

void button_init(button_t *button, bool raw_pressed, uint32_t now_ms,
                 uint32_t debounce_ms)
{
    button->pressed = raw_pressed;
    button->candidate = raw_pressed;
    button->candidate_since_ms = now_ms;
    button->debounce_ms = debounce_ms;
}

button_event_t button_update(button_t *button, bool raw_pressed, uint32_t now_ms)
{
    if (raw_pressed != button->candidate)
    {
        /* Level changed (or bounced): restart the stability timer. */
        button->candidate = raw_pressed;
        button->candidate_since_ms = now_ms;
        return BUTTON_EVENT_NONE;
    }

    if ((raw_pressed != button->pressed) &&
        ((uint32_t)(now_ms - button->candidate_since_ms) >= button->debounce_ms))
    {
        button->pressed = raw_pressed;
        return raw_pressed ? BUTTON_EVENT_PRESSED : BUTTON_EVENT_RELEASED;
    }
    return BUTTON_EVENT_NONE;
}

bool button_is_pressed(const button_t *button)
{
    return button->pressed;
}
