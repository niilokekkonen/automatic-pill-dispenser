//
// Created by niilo on 11/27/2026.
//
#include <stdint.h>
#include "pico/stdlib.h"
#include "input.h"
#include "buttons.h"
#include "events.h"
#include "piezo.h"

// Edge flags, written by the interrupt and read by recovery.c
volatile bool opto_first_edge = false;
volatile bool opto_second_edge = false;

static void isr_handler(uint gpio, uint32_t events);
static void sw0_pressed(void);
static void sw1_pressed(void);
static void piezo_detected(void);
static void opto_fork_edge(uint32_t events);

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
	else if (gpio == OPT_SENSOR_GPIO)
		opto_fork_edge(events);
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

// Sets the flag matching the opto fork edge type, no debounce so no edge is missed
static void opto_fork_edge(uint32_t events)
{
	if (events & GPIO_IRQ_EDGE_FALL) opto_first_edge = true;
	if (events & GPIO_IRQ_EDGE_RISE) opto_second_edge = true;
}

// Resets both flags so only a new edge is detected
void opto_fork_clear_edges(void)
{
	opto_first_edge = false;
	opto_second_edge = false;
}

// Enables or disables the opto fork interrupt
void opto_fork_irq_enable(bool enable)
{
	if (enable)
	{
		// Drop any edge that is already pending, so it cannot fire right after enabling
		gpio_acknowledge_irq(OPT_SENSOR_GPIO, GPIO_IRQ_EDGE_FALL | GPIO_IRQ_EDGE_RISE);
		// Start with clean flags
		opto_fork_clear_edges();
	}
	// Turn the falling and rising edge interrupts on or off
	gpio_set_irq_enabled(OPT_SENSOR_GPIO, GPIO_IRQ_EDGE_FALL | GPIO_IRQ_EDGE_RISE, enable);
}