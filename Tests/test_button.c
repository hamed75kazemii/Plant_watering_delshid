#include <assert.h>
#include <stdio.h>

#include "lib/button.h"

int main(void)
{
    button_t b;

    button_init(&b, false, 0U, 30U);
    assert(!button_is_pressed(&b));
    assert(button_update(&b, false, 10U) == BUTTON_EVENT_NONE);

    /* Contact bounce shorter than the debounce time produces nothing. */
    assert(button_update(&b, true, 100U) == BUTTON_EVENT_NONE);
    assert(button_update(&b, false, 105U) == BUTTON_EVENT_NONE);
    assert(button_update(&b, true, 110U) == BUTTON_EVENT_NONE);
    assert(button_update(&b, true, 139U) == BUTTON_EVENT_NONE);
    /* Stable for 30 ms: exactly one PRESSED. */
    assert(button_update(&b, true, 140U) == BUTTON_EVENT_PRESSED);
    assert(button_is_pressed(&b));
    assert(button_update(&b, true, 141U) == BUTTON_EVENT_NONE);
    assert(button_update(&b, true, 5000U) == BUTTON_EVENT_NONE);

    assert(button_update(&b, false, 5001U) == BUTTON_EVENT_NONE);
    assert(button_update(&b, false, 5031U) == BUTTON_EVENT_RELEASED);
    assert(!button_is_pressed(&b));

    /* Works across the tick counter wrap. */
    button_init(&b, false, UINT32_MAX - 10U, 30U);
    assert(button_update(&b, true, UINT32_MAX - 5U) == BUTTON_EVENT_NONE);
    assert(button_update(&b, true, 20U) == BUTTON_EVENT_NONE);
    assert(button_update(&b, true, 24U) == BUTTON_EVENT_PRESSED);

    /* Held at power-up: no event until it is released and pressed again. */
    button_init(&b, true, 0U, 30U);
    assert(button_update(&b, true, 1000U) == BUTTON_EVENT_NONE);
    assert(button_update(&b, false, 1001U) == BUTTON_EVENT_NONE);
    assert(button_update(&b, false, 1040U) == BUTTON_EVENT_RELEASED);

    puts("Button tests passed");
    return 0;
}
