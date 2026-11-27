#ifndef CALIB_H
#define CALIB_H

#include <stdbool.h>
#include <stdint.h>

#include "states.h"

static uint16_t calib_steps();
static int steps_until_falling_edge();
static int16_t offset_correction(shared_data_t* shared);

#endif
