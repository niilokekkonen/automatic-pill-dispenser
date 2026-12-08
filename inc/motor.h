//
// Created by niilo on 11/27/2026.
//

#ifndef MOLLY_MACHINE_MOTOR_H
#define MOLLY_MACHINE_MOTOR_H
#include "pico/types.h"

#define STEPS_IN_SEQ 8
#define STEP_MOTOR_A 2 // ln1 = A
#define STEP_MOTOR_B 3 // ln2 = B
#define STEP_MOTOR_C 6 // ln3 = C
#define STEP_MOTOR_D 13 // ln4 = D
#define STEP_MOTOR_MASK ((1u << STEP_MOTOR_A) | (1u <<STEP_MOTOR_B) | (1u <<STEP_MOTOR_C) | (1u <<STEP_MOTOR_D))
#define MOTOR_CW 1 // Spins motor Clockwise
#define MOTOR_CCW 7 // Spins motor Counter Clock Wise

#define NORMAL_SPEED 3
#define SLOW_SPEED 8
#define FAST_SPEED 2

typedef struct
{
	bool calibrated; // calibrated
	bool running;
	uint32_t steps_per_rev;
	uint32_t steps_left; // Steps left in one turn
	absolute_time_t nxt_step_time;
	uint32_t step_delay_ms;
	uint32_t direction; // 1 CW or 7 CCW
	uint8_t sequence_index; // To store sequence index
	int16_t offset; // Offset from calib
} motor_state_t;

bool start_motor(motor_state_t *motor_state, uint32_t steps, uint32_t direction, uint32_t step_delay_ms);
void update_motor(motor_state_t *motor_state);
bool is_motor_running(const motor_state_t *motor_state);

uint8_t take_step(uint8_t seq_index, uint8_t direction);

#endif //MOLLY_MACHINE_MOTOR_H
