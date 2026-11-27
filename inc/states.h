//
// Created by niilo on 11/27/2026.
//

#ifndef MOLLY_MACHINE_STATES_H
#define MOLLY_MACHINE_STATES_H
#include <stdint.h>

#include "motor.h"

#define PILL_DROP_TIME_MS 200 // Approximated using s = 1/2gt^2
#define OPT_SENSOR_GPIO 28
#define PIEZO_SENSOR_GPIO 27
#define PIEZO_DEBOUNCE_US 200000ULL

// States for whole machine
typedef enum state_t
{
    BOOT,
    CALIB,
    WAIT_FOR_BTN,
    DISPENSE,
} state_t;

// States for dispense logic
typedef enum dispense_state_t
{
    WAIT_FOR_FORK,
    WAIT_FOR_DROP,
    NEXT_PILL_TIMER,
    MOVE_MOTOR,
    OUT_OF_PILLS
} dispense_state_t;

// Shared data on higher state machine
typedef struct shared_data
{
    state_t cur_state;
    uint8_t cur_slot; // 0-7 indicates the position of the dispense wheel
    uint32_t nxt_dispense_stamp; // timestamp for next dispense time
    motor_state_t motor_status;
} shared_data_t;

// Sub state machine for dispense logic
typedef struct dispense_data_t
{
    dispense_state_t sub_state;
    uint32_t drop_start_us;
    uint8_t prev_fork;
    uint8_t pills_dispensed;
}dispense_data_t;

state_t boot(void);
state_t calib(shared_data_t* shared);

dispense_state_t wait_for_fork(shared_data_t *shared, dispense_data_t *dispense_data);
dispense_state_t wait_for_drop(shared_data_t *shared, dispense_data_t *dispense_data);

#endif //MOLLY_MACHINE_STATES_H
