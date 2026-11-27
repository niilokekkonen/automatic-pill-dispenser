//
// Created by niilo on 11/25/2026.
//
#include "../inc/leds.h"

#include "hardware/timer.h"

// Inits GPIO pins as output
void init_leds(uint32_t led_mask)
{
	// Initialize LED pins with mask
	gpio_init_mask(led_mask);
	gpio_set_dir_out_masked(led_mask);
}

// Sets LED pin according to value
// value 1 = on, value 0 = off
void set_led(uint8_t led_pin, uint8_t value)
{
	gpio_put(led_pin, value);
}

// Blinks the LED given as param (non-blocking)
void blink_led(uint16_t led_pin)
{
	uint32_t now = time_us_32();
	static uint32_t last_toggle_us = 0;
	if (now - last_toggle_us >= BLINK_TIMEOUT_US)
	{
		last_toggle_us = now;
		uint8_t new_state = !gpio_get_out_level(led_pin);
		set_led(led_pin, new_state);
	}
}

// Blinks led pin N times
// returns true if blinked N times
// else false
bool blink_n_times(const uint16_t led_pin, const uint16_t n_times)
{
	uint32_t now = time_us_32();
	static uint8_t times_blinked = 0;
	static uint32_t last_toggle_us = 0;
	if (now - last_toggle_us >= BLINK_TIMEOUT_US)
	{
		last_toggle_us = now;
		uint8_t new_state = !gpio_get_out_level(led_pin);
		set_led(led_pin, new_state);
		if (!new_state) times_blinked++;
		if (times_blinked >= n_times)
		{
			times_blinked = 0;
			set_led(led_pin, 0);
			return true;
		}
	}
	return false;
}
