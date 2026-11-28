//
// Created by niilo on 11/27/2026.
//
#include <stdint.h>
#include "pico/stdlib.h"
#include "input.h"
#include "piezo.h"
#include "buttons.h"
#include "events.h"

static void isr_handler(uint gpio, uint32_t events);

void init_input(void)
{
	gpio_set_irq_enabled_with_callback(SW0_PIN, GPIO_IRQ_EDGE_FALL , true, &isr_handler);
	// use for new interrupts -> gpio_set_irq_enabled(ADD_PIN HERE, GPIO_IRQ_EDGE_RISE, true);
	gpio_set_irq_enabled(PIEZO_PIN, GPIO_IRQ_EDGE_FALL, true);
}

static void isr_handler(uint gpio, uint32_t events)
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
	if (gpio == PIEZO_PIN)
	{
		static uint32_t last_piezo_us = 0;
		uint32_t cur_time_us = time_us_32();

		if (cur_time_us - last_piezo_us >= PIEZO_DEBOUNCE_US)
		{
			add_event(EVENT_PIEZO);
			last_piezo_us = cur_time_us;
		}
	}
}
