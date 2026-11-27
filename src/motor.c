//
// Created by niilo on 11/27/2026.
//
#include <stdint.h>
#include "motor.h"
#include "states.h"

#include "hardware/gpio.h"
#include "pico/time.h"

static uint32_t binary_map(uint8_t current_state);
static const uint8_t half_step_arr[STEPS_IN_SEQ] = {
	0b1000, // A = 1. Step 1
	0b1100, // A, B = 1. Step 2
	0b0100, // B = 1. Step 3
	0b0110, // B,C = 1. Step 4
	0b0010, // C = 1. Step 5
	0b0011, // C, D = 1. Step 6
	0b0001, // D = 1. Step 7
	0b1001, // A, D = 1. Step 8
};

// Initialize motor pins and opto fork
void init_motor(void)
{
	gpio_init(OPT_SENSOR_GPIO);
	gpio_pull_up(OPT_SENSOR_GPIO);
	gpio_init_mask(STEP_MOTOR_MASK);
	gpio_set_dir(OPT_SENSOR_GPIO, GPIO_IN); // Opto fork is input
	gpio_set_dir_out_masked(STEP_MOTOR_MASK); // Stepper motor mask is output.
}

// Moves the motor one half step
// updates + returns updated sequence index
uint32_t take_step(uint8_t seq_index, uint8_t direction)
{
	uint8_t cur_state = half_step_arr[seq_index];
	// Looping index, direction = 1 or 7, depending on direction
	seq_index = (seq_index + direction) % STEPS_IN_SEQ;
	uint32_t mapped_mask = binary_map(cur_state);
	gpio_put_masked(STEP_MOTOR_MASK, mapped_mask);
	sleep_ms(MOTOR_SLEEP_TIME_MS);
	return seq_index;
}

// Current state = 4 bit state. MSB = A, LSB = D
// maps the GPIO pins to the A,B,C,D states in each step
// Returns mapped mask
static uint32_t binary_map(const uint8_t current_state)
{
	uint32_t mapped_mask = 0;
	if (current_state & 0x8) // 0b1000 A is on
		mapped_mask |= 1u << STEP_MOTOR_A;
	if (current_state & 0x4) // 0b0100 B is on
		mapped_mask |= 1u << STEP_MOTOR_B;
	if (current_state & 0x2) // 0b0010 C is on
		mapped_mask |= 1u << STEP_MOTOR_C;
	if (current_state & 0x1) // 0b0001 D is on
		mapped_mask |= 1u << STEP_MOTOR_D;
	// Return the combined mask
	return mapped_mask;
}

// runs the motor for N * 1/8 of a revolution.
// Saves last index to struct via ptr
void run_n(motor_state_t *motor_status, int N, uint32_t direction)
{
	uint32_t max_steps = motor_status->steps_per_rev; // Steps per rev approx 4096
	uint8_t seq_index = motor_status->sequence_index;
	if (N != 0)
	{

		uint32_t drive_motor = max_steps * N / 8;
		while (drive_motor != 0)
		{
			seq_index = take_step(seq_index, direction);
			drive_motor--;
		}
	}
	motor_status->sequence_index = seq_index;
}

