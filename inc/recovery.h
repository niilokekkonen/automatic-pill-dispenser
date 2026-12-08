//
// Created by isoli on 4.12.2026.
//

#ifndef MOLLY_MACHINE_RECOVERY_H
#define MOLLY_MACHINE_RECOVERY_H
// shared_data_t and motor_state_t
#include "states.h"
#include "stdlib.h"
#include "calib.h"

// Finds the opto fork, measures its width and moves the wheel to the center
void recovery_calib(shared_data_t *shared);
#endif //MOLLY_MACHINE_RECOVERY_H
