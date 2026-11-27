#ifndef CALIB_H
#define CALIB_H

#include <stdbool.h>
#include <stdint.h>

uint16_t calib_steps();
static int steps_until_falling_edge();
uint16_t offset_correction();

#endif
