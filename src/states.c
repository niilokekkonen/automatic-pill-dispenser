//
// Created by niilo on 11/27/2026.
//
#include "states.h"

#include "events.h"
#include "leds.h"

// Boot state
// Return next state(calib if btn pressed) else stays in boot
state_t boot(void)
{
	blink_led(LED1_PIN);
	event_t event;
	if (remove_event(&event))
	{
		if (event == EVENT_SW0)
		{
			set_led(LED1_PIN, 0);
			return CALIB;
		}
	}
	return BOOT;
}