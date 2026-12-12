//
// Created by niilo on 11/27/2026.
//

#ifndef MOLLY_MACHINE_INPUT_H
#define MOLLY_MACHINE_INPUT_H

#include "events.h"
#include <stdbool.h>

#define BTN_DEBOUNCE_US 50000
#define OPT_SENSOR_GPIO 28

// piezo and button interrupts
void init_input(void);
#endif

