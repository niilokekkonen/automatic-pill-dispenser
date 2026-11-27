//
// Created by niilo on 11/25/2026.
//

#ifndef MOLLY_MACHINE_LEDS_H
#define MOLLY_MACHINE_LEDS_H
#include <stdint.h>
#include "hardware/gpio.h"

#define BLINK_TIMEOUT_US 500000 // 500 ms

#define LED1_PIN 20
#define LED2_PIN 21
#define LED3_PIN 22
#define LED_MASK ((1u << LED1_PIN) | (1u << LED2_PIN) | (1u << LED3_PIN))
#define BLINK_OUT_OF_PILLS 5 // blink count when pills run out

void init_leds(uint32_t led_mask);
void set_led(uint8_t led_pin, uint8_t value);
void blink_led(uint16_t led_pin);

// TODO: void blink_n_times(uint16_t led_pin, uint16_t n_times);

#endif //MOLLY_MACHINE_LEDS_H
