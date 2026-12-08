#include <stdio.h>
#include "recovery.h"
#include "input.h"
#include "motor.h"

// Step count given to start_motor(), large enough that the edge always stops the motor first
#define RECOVERY_FIND_STEPS 100000
// How many CW + CCW pairs are measured
#define RECOVERY_MOVES 6

// Moves the motor in one direction until the opto fork gives a rising edge
// Returns the steps taken
static uint32_t move_until_rise(shared_data_t *shared, uint32_t direction) {
    // Forget old edges, so only a new edge stops this movement
    opto_fork_clear_edges();
    // Sets running, steps_left, direction, step_delay_ms and nxt_step_time in motor_status
    start_motor(&shared->motor_status, RECOVERY_FIND_STEPS, direction, NORMAL_SPEED);
    // Loop until the interrupt sets the rising edge flag
    while (!opto_second_edge && is_motor_running(&shared->motor_status)) {
        // Takes a step when the step delay has passed
        update_motor(&shared->motor_status);
    }
    // Stop the motor by hand, otherwise the next start_motor() would fail
    shared->motor_status.running = false;
    // Steps used = steps requested - steps not taken
    return RECOVERY_FIND_STEPS - shared->motor_status.steps_left;
}

static uint32_t move_until_fall(shared_data_t *shared, uint32_t direction) {
    opto_fork_clear_edges();
    start_motor(&shared->motor_status, RECOVERY_FIND_STEPS, direction, NORMAL_SPEED);
    while (!opto_first_edge && is_motor_running(&shared->motor_status)) {
        update_motor(&shared->motor_status);
    }
    shared->motor_status.running = false;
    return RECOVERY_FIND_STEPS - shared->motor_status.steps_left;
}

// Finds the opto fork, measures its width by moving back and forth, then moves to its center
void recovery_calib(shared_data_t *shared) {
    // Make sure start_motor() is not blocked by an old run
    shared->motor_status.running = false;

    // Clears old edges and turns on the opto fork interrupt only for recovery
    opto_fork_irq_enable(true);

    // First search: turn CCW until a rising edge, so the wheel is at a known place
    move_until_rise(shared, MOTOR_CCW);

    start_motor(&shared->motor_status, 20, MOTOR_CCW, NORMAL_SPEED);
    while (is_motor_running(&shared->motor_status)) {
        update_motor(&shared->motor_status);
    }

    move_until_fall(shared, MOTOR_CW);

    // Turn the interrupt off, it is not needed after measuring
    opto_fork_irq_enable(false);

    // Total / 12 movements = average movement, / 2 = half of it, the way to the center
    uint32_t steps_to_center = abs(shared->motor_status.offset);
    printf("steps to center: %u\n", steps_to_center);

    // Start the last move CW to the center
    start_motor(&shared->motor_status, steps_to_center, MOTOR_CW, NORMAL_SPEED);
    // Wait until all steps are taken
    while (is_motor_running(&shared->motor_status)) {
        update_motor(&shared->motor_status);
    }
}
