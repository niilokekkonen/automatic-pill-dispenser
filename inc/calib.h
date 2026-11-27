#ifndef CALIB_H
#define CALIB_H

#define STEP_BUFFER 200
#include <stdbool.h>
#include <stdint.h>

#include "states.h"

uint16_t calib_steps(shared_data_t* shared);
static int steps_until_falling_edge(shared_data_t* shared);
int16_t offset_correction(shared_data_t* shared);

#endif
