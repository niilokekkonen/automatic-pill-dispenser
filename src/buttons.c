//
// Created by niilo on 11/27/2026.
//
#include "buttons.h"

static void pull_up(void);

// Inits GPIO pins as pull_up input
void init_buttons(uint32_t btn_mask)
{
	gpio_init_mask(btn_mask);
	gpio_set_dir_in_masked(btn_mask);
	pull_up();
}
// Pulls up 3 GPIO pins
static void pull_up(void)
{
	gpio_pull_up(SW0_PIN);
	gpio_pull_up(SW1_PIN);
	gpio_pull_up(SW2_PIN);
}