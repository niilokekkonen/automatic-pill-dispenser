#ifndef MOLLY_MACHINE_INIT_H
#define MOLLY_MACHINE_INIT_H

#include "hardware/gpio.h"
#include "states.h"
#include "buttons.h"
#include "events.h"
#include "input.h"

void init_buttons(uint32_t btn_mask);
void init_input(void);
void init_leds(uint32_t led_mask);
void init_motor(void);
void init_optofork(void);
void init_piezo(void);

#endif