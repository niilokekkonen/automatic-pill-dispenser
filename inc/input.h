//
// Created by niilo on 11/27/2026.
//

#ifndef MOLLY_MACHINE_INPUT_H
#define MOLLY_MACHINE_INPUT_H

#include "events.h"
#include <stdbool.h>

#define BTN_DEBOUNCE_US 50000
#define OPT_SENSOR_GPIO 28

// declaration of Opto fork edge flags, for rec_calib
extern volatile bool opto_first_edge;
extern volatile bool opto_second_edge;

// piezo and button interrupts
void init_input(void);
// Turns the opto fork interrupt on or off, used by the recovery calibration
void opto_fork_irq_enable(bool enable);
// Resets both opto fork edge flags
void opto_fork_clear_edges(void);
#endif

