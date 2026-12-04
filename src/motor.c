//
// Created by niilo on 11/27/2026.
//
#include <stdint.h>
#include "motor.h"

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

// Moves the motor one half step
// updates + returns updated sequence index
uint8_t take_step(uint8_t seq_index, uint8_t direction)
{
	uint8_t cur_state = half_step_arr[seq_index];
	// Looping index, direction = 1 or 7, depending on direction
	seq_index = (seq_index + direction) % STEPS_IN_SEQ;
	uint32_t mapped_mask = binary_map(cur_state);
	gpio_put_masked(STEP_MOTOR_MASK, mapped_mask);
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

// Starts the motor
// Returns true if successfully started motor
// Returns false if already running, steps == 0 or delay between steps == 0
// Or if direction != CW(1) or CCW(7) return false
bool start_motor(motor_state_t *motor_state, uint32_t steps, uint32_t direction, uint32_t step_delay_ms)
{
	if (motor_state->running || steps == 0 || step_delay_ms == 0) return false;
	if (direction != MOTOR_CW && direction != MOTOR_CCW) return false;
	motor_state->steps_left = steps;
	motor_state->direction = direction;
	motor_state->nxt_step_time = get_absolute_time();
	motor_state->step_delay_ms = step_delay_ms;
	motor_state->running = true;
	return true;
}

// Updates the stepper motor according to the data in motor_state_t struct
// Uses next step time to see if it needs to move.
void update_motor(motor_state_t *motor_state)
{
	// Return if motor is NOT running or the time to next step has not been reached
	if (!motor_state->running || !time_reached(motor_state->nxt_step_time)) {return;}
	motor_state->sequence_index = take_step(motor_state->sequence_index, motor_state->direction);
	motor_state->steps_left--;
	motor_state->nxt_step_time = delayed_by_ms(motor_state->nxt_step_time, motor_state->step_delay_ms);
	// Checking if the schedule has fallen behind (e.g. printf takes time in main)
	if (absolute_time_diff_us(motor_state->nxt_step_time,
		get_absolute_time()) > 2 *motor_state->step_delay_ms * 1000)
		motor_state->nxt_step_time = get_absolute_time();
	if (motor_state->steps_left == 0) {motor_state->running = false;}
}

// Checks if motor is running or not
// Returns true if running, else false
bool is_motor_running(const motor_state_t *motor_state)
{
	return motor_state->running;
}