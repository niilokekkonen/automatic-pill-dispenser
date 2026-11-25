//
// Created by niilo on 11/25/2026.
//

#ifndef MOLLY_MACHINE_LEDS_H
#define MOLLY_MACHINE_LEDS_H
#include <stdint.h>
#include "hardware/gpio.h"

void init_leds(uint32_t led_mask);
void set_led(uint8_t led, uint8_t value);
void blink_led(uint16_t led_pin);

#endif //MOLLY_MACHINE_LEDS_H
