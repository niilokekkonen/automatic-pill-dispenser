//
// Created by niilo on 11/27/2026.
//
#include "buttons.h"



// Pulls up 3 GPIO pins
void pull_up(void)
{
	gpio_pull_up(SW0_PIN);
	gpio_pull_up(SW1_PIN);
	gpio_pull_up(SW2_PIN);
}