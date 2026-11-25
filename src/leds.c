//
// Created by niilo on 11/25/2026.
//
#include "../inc/leds.h"

// Inits GPIO pins as output
void init_leds(uint32_t led_mask)
{
	// Initialize LED pins with mask
	gpio_init_mask(led_mask);
	gpio_set_dir_masked(led_mask, led_mask);
}

// Sets LED pin according to value
// value 1 = on, value 0 = off
void set_led(uint8_t led, uint8_t value)
{
		gpio_put(led, value);
}