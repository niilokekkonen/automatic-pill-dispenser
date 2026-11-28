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
// Waits for btn after calib
state_t wait_for_btn(void)
{
    set_led(LED2_PIN, 1);
    event_t event;
    if (remove_event(&event))
    {
        if (event == EVENT_SW1)
        {
            set_led(LED2_PIN, 0);
            return DISPENSE;
        }
    }
    return WAIT_FOR_BTN;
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

/*
// Substate functions for dispense state
dispense_state_t wait_for_fork(shared_data_t *shared, dispense_data_t *dispense_data)
{
    uint8_t cur_fork = gpio_get(OPTOFORK);
    if (cur_fork == 1 && dispense_data->prev_fork == 0)
    {
        clear_event_queue(); // Clear event queue before waiting for piezo
        // Rising edge detected
        dispense_data->drop_start_us = time_us_32();
        return WAIT_FOR_DROP;
    }
    dispense_data->prev_fork = cur_fork;
    return WAIT_FOR_FORK;
}

dispense_state_t wait_for_drop(shared_data_t *shared, dispense_data_t *dispense_data)
{
    event_t event;
    if (remove_event(&event))
    {
        if (event == EVENT_PIEZO)
        {
            dispense_data->pills_dispensed++;
            return NEXT_PILL_TIMER;
        }
        return WAIT_FOR_DROP;
    }

    if (time_us_32() - dispense_data->drop_start_us >= PILL_DROP_TIME_MS * 1000)
    {
        return OUT_OF_PILLS;
    }
    return WAIT_FOR_DROP;
}
*/