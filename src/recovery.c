#include <stdio.h>
#include "pico/time.h"
#include "recovery.h"
#include "calib.h"
#include "motor.h"

static void move_steps(shared_data_t *shared, uint32_t steps, uint32_t direction, uint32_t speed) {
    if (steps == 0) {
        return;
    }
    start_motor(&shared->motor_status, steps, direction, speed);
    shared->motor_status.nxt_step_time = make_timeout_time_ms(speed);
    while (is_motor_running(&shared->motor_status)) {
        update_motor(&shared->motor_status);
    }
}

// Finds the opto fork edge the same way calib.c does then applies the saved offset to reach slot 0
void recovery_calib(shared_data_t *shared) {
    shared->motor_status.running = false;

    steps_until_rising_edge(&shared->motor_status.sequence_index);
    move_steps(shared, EDGE_CLEAR_STEPS, MOTOR_CCW, FAST_SPEED);
    steps_until_falling_edge(&shared->motor_status.sequence_index);

    int16_t offset = shared->motor_status.offset;
    printf("steps to center (offset): %d\n", offset);

    if (offset > 0) {
        move_steps(shared, EDGE_CLEAR_STEPS, MOTOR_CW, FAST_SPEED);
        steps_until_rising_edge(&shared->motor_status.sequence_index);
        move_steps(shared, (uint32_t) offset, MOTOR_CCW, NORMAL_SPEED);
    } else if (offset < 0) {
        move_steps(shared, (uint32_t) (-(int) offset), MOTOR_CW, NORMAL_SPEED);
    }
}
