//
// Created by niilo on 11/27/2026.
//
#include "states.h"

#include "calib.h"
#include "events.h"
#include "leds.h"

// Boot state
// Return next state(calib if btn pressed) else stays in boot
state_t boot(void)
{
    blink_led(LED1_PIN);
    event_t event;
    if (remove_event(&event))
    {
        if (event == EVENT_SW0)
        {
            set_led(LED1_PIN, 0);
            return CALIB;
        }
    }
    return BOOT;
}

state_t calib(shared_data_t* shared)
{
    shared->motor_status.steps_per_rev = calib_steps(shared);
    blink_led(LED1_PIN);
    event_t event;

    bool pressed = false;
    while (pressed == false)
    {
        remove_event(&event);
        if (event == EVENT_SW0)
        {
            set_led(LED1_PIN, 0);
            pressed = true;
        }
    }
    const int16_t offset = offset_correction(shared);

    if (offset == INT16_MIN)
    {
        // error handling
    }
    else
    {
        shared->motor_status.offset = offset;
    }
    return DISPENSE;
}
