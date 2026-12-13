//
// Created by niilo on 11/27/2026.
//
#include <stdint.h>
#include "pico/stdlib.h"
#include "input.h"
#include "buttons.h"
#include "events.h"
#include "piezo.h"



static void isr_handler(uint gpio, uint32_t events);
static void sw0_pressed(void);
static void sw1_pressed(void);
static void piezo_detected(void);

void init_input(void)
{
	gpio_set_irq_enabled_with_callback(SW0_PIN, GPIO_IRQ_EDGE_FALL , true, &isr_handler);
	gpio_set_irq_enabled(SW1_PIN, GPIO_IRQ_EDGE_FALL, true); // <- use for new interrupts
	gpio_set_irq_enabled(PIEZO_PIN, GPIO_IRQ_EDGE_FALL, true);
}

static void isr_handler(uint gpio, uint32_t events)
{
	if (!(events & GPIO_IRQ_EDGE_FALL)) return;
	if (gpio == SW0_PIN)
		sw0_pressed();
	else if (gpio == SW1_PIN)
		sw1_pressed();
	else if (gpio == PIEZO_PIN)
		piezo_detected();
}

static void sw0_pressed(void)
{
	static uint32_t last_sw0_press_us = 0;
	uint32_t cur_time_us = time_us_32();
	if (cur_time_us - last_sw0_press_us >= BTN_DEBOUNCE_US)
	{
		add_event(EVENT_SW0);
	}
	last_sw0_press_us = cur_time_us;
}

static void sw1_pressed(void)
{
	static uint32_t last_sw1_press_us = 0;
	uint32_t cur_time_us = time_us_32();
	if (cur_time_us - last_sw1_press_us >= BTN_DEBOUNCE_US)
	{
		add_event(EVENT_SW1);
	}
	last_sw1_press_us = cur_time_us;
}

static void piezo_detected(void)
{
	static uint32_t last_piezo_us = 0;
	uint32_t cur_time_us = time_us_32();

	if (cur_time_us - last_piezo_us >= PIEZO_DEBOUNCE_US)
	{
		add_event(EVENT_PIEZO);
		last_piezo_us = cur_time_us;
	}
}
