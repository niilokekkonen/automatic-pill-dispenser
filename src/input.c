//
// Created by niilo on 11/27/2026.
//
#include <stdint.h>
#include "pico/stdlib.h"
#include "input.h"
#include "buttons.h"
#include "events.h"



void isr_handler(uint gpio, uint32_t events)
{
	if (gpio == SW0_PIN)
	{
		static uint32_t last_sw0_press_us = 0;
		uint32_t cur_time_us = time_us_32();
		if (cur_time_us - last_sw0_press_us >= BTN_DEBOUNCE_US)
		{
			add_event(EVENT_SW0);
		}
		last_sw0_press_us = cur_time_us;
	}
}
