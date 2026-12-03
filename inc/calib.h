// Created by Jasper

#ifndef CALIB_H
#define CALIB_H

#define STEP_BUFFER 50
#include <stdbool.h>
#include <stdint.h>

#include "states.h"

typedef struct
{
    absolute_time_t next_step;
    uint64_t last_drop_us;
    uint32_t steps_per_rev;
    uint8_t seq_index;
} offset_context_t;

uint16_t calib_steps(shared_data_t* shared);
static int steps_until_falling_edge(shared_data_t* shared);
int16_t offset_correction(shared_data_t* shared);

#endif
