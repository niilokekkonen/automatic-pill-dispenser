//
// Created by niilo on 11/27/2026.
//

#ifndef MOLLY_MACHINE_STATES_H
#define MOLLY_MACHINE_STATES_H
#include <stdint.h>

#include "motor.h"

#define PILL_DROP_TIME_MS 200 // Approximated using s = 1/2gt^2

typedef enum state_t
{
    BOOT,
    CALIB,
    DISPENSE,
} state_t;

typedef struct shared_data
{
    state_t cur_state;
    uint8_t cur_slot; // 0-7 indicates the position of the dispense wheel
    uint8_t seq_idx; // motor sequence index
    uint32_t nxt_dispense_stamp; // timestamp for next dispense time
    uint16_t steps_per_rev; // steps per one revolution
    int16_t offset; // Offset from calib
} shared_data_t;

state_t boot(void);
state_t calib(shared_data_t* shared);

#endif //MOLLY_MACHINE_STATES_H
