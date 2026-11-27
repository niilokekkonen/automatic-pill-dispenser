//
// Created by niilo on 11/27/2026.
//

#ifndef MOLLY_MACHINE_BUTTONS_H
#define MOLLY_MACHINE_BUTTONS_H
#include "hardware/gpio.h"

#define SW0_PIN 9
#define SW1_PIN 8
#define SW2_PIN 7
#define BTN_MASK (1u << (SW0_PIN) | 1u <<(SW1_PIN) | 1u << (SW2_PIN))
#define BTN_COUNT 3

void init_buttons(uint32_t btn_mask);


#endif //MOLLY_MACHINE_BUTTONS_H
