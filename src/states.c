//
// Created by niilo on 11/27/2026.
//
#include "states.h"

#include "calib.h"
#include "events.h"
#include "leds.h"

#include "stdio.h"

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
    printf("[CALIB 1] starting calib_steps\n");

    shared->motor_status.steps_per_rev = calib_steps(shared);

    printf("[CALIB 2] calib_steps done: steps_per_rev=%u\n", shared->motor_status.steps_per_rev);

    printf("[CALIB 3] calling blink_led\n");
    blink_led(LED1_PIN);

    printf("[CALIB 4] waiting for EVENT_SW0\n");
    event_t event;

    bool pressed = false;
    while (pressed == false)
    {
        remove_event(&event);
        if (event == EVENT_SW0)
        {
            printf("[CALIB 5] EVENT_SW0 received\n");
            set_led(LED1_PIN, 0);
            pressed = true;
        }
    }
    printf("[CALIB 6] calling offset_correction\n");
    const int16_t offset = offset_correction(shared);
    printf("[CALIB 7] offset_correction returned: %d\n", offset);

    if (offset == INT16_MIN)
    {
        printf("[CALIB 8] ERROR: offset_correction failed (INT16_MIN)\n");
    }
    else
    {
        shared->motor_status.offset = offset;
    }
    printf("[CALIB 9] returning DISPENSE\n");
    return DISPENSE;
}
