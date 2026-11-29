#include "init.h"
// Inits GPIO pins as pull_up input
void init_buttons(uint32_t btn_mask)
{
    gpio_init_mask(btn_mask);
    gpio_set_dir_in_masked(btn_mask);
    pull_up();
}

// Inits GPIO pins as output
void init_leds(uint32_t led_mask)
{
    // Initialize LED pins with mask
    gpio_init_mask(led_mask);
    gpio_set_dir_out_masked(led_mask);
}

// Initialize motor pins and opto fork
void init_motor(void)
{
    gpio_init_mask(STEP_MOTOR_MASK);
    gpio_set_dir_out_masked(STEP_MOTOR_MASK); // Stepper motor mask is output
}

void init_optofork(void)
{
    gpio_init(OPT_SENSOR_GPIO);
    gpio_pull_up(OPT_SENSOR_GPIO);
    gpio_set_dir(OPT_SENSOR_GPIO, GPIO_IN); // Opto fork is input
}