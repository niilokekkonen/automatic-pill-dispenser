//
// Created by niilo on 11/27/2026.
//

#ifndef PILL_DISPENSER_BUTTONS_H
#define PILL_DISPENSER_BUTTONS_H
#include "hardware/gpio.h"

#define SW0_PIN 9
#define SW1_PIN 8
#define SW2_PIN 7
#define BTN_MASK (1u << (SW0_PIN) | 1u <<(SW1_PIN) | 1u << (SW2_PIN))
#define BTN_COUNT 3
#define BTN_DEBOUNCE_MS 50

void init_buttons(uint32_t btn_mask);
void pull_up(void);


#endif //PILL_DISPENSER_BUTTONS_H
