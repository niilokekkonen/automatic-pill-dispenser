//
// Created by niilo on 11/25/2026.
//

#ifndef PILL_DISPENSER_LEDS_H
#define PILL_DISPENSER_LEDS_H
#include <stdint.h>
#include "hardware/gpio.h"

#define BLINK_TIMEOUT_US 500000 // 500 ms

#define LED1_PIN 20
#define LED2_PIN 21
#define LED3_PIN 22
#define LED_MASK ((1u << LED1_PIN) | (1u << LED2_PIN) | (1u << LED3_PIN))

void init_leds(uint32_t led_mask);
void set_led(uint8_t led_pin, uint8_t value);
void blink_led(uint16_t led_pin);

#endif //PILL_DISPENSER_LEDS_H
