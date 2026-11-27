//
// Created by niilo on 11/27/2026.
//

#ifndef MOLLY_MACHINE_MOTOR_H
#define MOLLY_MACHINE_MOTOR_H
#include <stdbool.h>

#define STEPS_IN_SEQ 8
#define STEP_MOTOR_A 2 // ln1 = A
#define STEP_MOTOR_B 3 // ln2 = B
#define STEP_MOTOR_C 6 // ln3 = C
#define STEP_MOTOR_D 13 // ln4 = D
#define STEP_MOTOR_MASK ((1u << STEP_MOTOR_A) | (1u <<STEP_MOTOR_B) | (1u <<STEP_MOTOR_C) | (1u <<STEP_MOTOR_D))
#define MOTOR_CW 1 // Spins motor Clockwise
#define MOTOR_CCW 7 // Spins motor Counter Clock Wise
#define MOTOR_SLEEP_TIME_MS 1

#define NORMAL_SPEED 2
#define SLOW_SPEED 6
#define FAST_SPEED 1

typedef struct
{
	bool calibrated; // calibrated
	uint32_t steps_per_rev;
	uint32_t direction; // 1 CW or 7 CCW
	uint8_t sequence_index; // To store sequence index after calibration
	int16_t offset; // Offset from calib
} motor_state_t;

void run_n(motor_state_t *motor_status, int N, uint32_t direction);
uint32_t take_step(uint8_t seq_index, uint8_t direction);
void init_motor(void);

#endif //MOLLY_MACHINE_MOTOR_H
