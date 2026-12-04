//
// Created by niilo on 11/27/2026.
//
#include "states.h"

#include "calib.h"
#include "events.h"
#include "leds.h"
#include "pico/time.h"
#include "stdio.h"

// Sub state machine for dispense logic
typedef struct
{
	dispense_state_t sub_state;
	absolute_time_t drop_timeout; // deadline for pill drop
	uint8_t pills_dispensed;
} dispense_data_t;


// Substate machine functions
static dispense_state_t wait_for_dose(shared_data_t *shared, dispense_data_t *dispense_d);
static dispense_state_t turning(shared_data_t *shared, dispense_data_t *dispense_d);
static dispense_state_t wait_for_drop(shared_data_t *shared, dispense_data_t *dispense_d);
static dispense_state_t blink(shared_data_t *shared, dispense_data_t *dispense_d);
static dispense_state_t check_slot(shared_data_t *shared);

static dispense_data_t dispense_data;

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

// Waits for btn after calib
state_t wait_aftr_calib(void)
{
	set_led(LED2_PIN, 1);
	event_t event;
	if (remove_event(&event))
	{
		if (event == EVENT_SW1)
		{
			set_led(LED2_PIN, 0);
			return DISPENSE;
		}
	}
	return WAIT_AFTR_CALIB;
}

state_t calib(shared_data_t *shared)
{
	clear_event_queue();
	printf("[CALIB 1] starting calib_steps\n");

	shared->motor_status.steps_per_rev = calib_steps(shared);

	printf("[CALIB 2] calib_steps done: steps_per_rev=%u\n", shared->motor_status.steps_per_rev);

	printf("[CALIB 3] calling blink_led\n");
	blink_led(LED1_PIN);

	printf("[CALIB 4] waiting for EVENT_SW0\n");
	event_t event;
	clear_event_queue();
	bool pressed = false;
	while (pressed == false)
	{
		remove_event(&event);
		if (event == EVENT_SW0)
		{
			printf("[CALIB 5] EVENT_SW0 received\n");
			set_led(LED1_PIN, 0);
			pressed = true;
		}
	}
	printf("[CALIB 6] calling offset_correction\n");
	const int16_t offset = offset_correction(shared);
	printf("[CALIB 7] offset_correction returned: %d\n", offset);

	if (offset == INT16_MIN)
	{
		printf("[CALIB 8] ERROR: offset_correction failed (INT16_MIN)\n");
	} else
	{
		shared->motor_status.offset = offset;
	}
	printf("[CALIB 9] returning DISPENSE\n");
	return WAIT_AFTR_CALIB;
}

// Recovery calibration after power loss during dispense
// Centers the wheel on the opto fork, then waits for the button like after a normal calib
state_t recovery(shared_data_t *shared)
{
	// Drop old button and piezo events
	clear_event_queue();
	printf("[RECOVERY 1] starting recovery_calib\n");
	// Find the fork and move to its center
	recovery_calib(shared);
	// The wheel is at the center, so slot position starts from 0
	shared->cur_slot = 0;
	printf("[RECOVERY 2] done\n");
	return WAIT_AFTR_CALIB; // return to wait after calib ?
}

// Inits the dispense settings before dispensing
// Returns true if init was successful
// Returns false if steps_per_rev is 0 or less (not calibrated)
bool init_dispense(shared_data_t *shared)
{
	if (shared->motor_status.steps_per_rev == 0) return false;
	dispense_data.drop_timeout = nil_time; // Reset drop timeout
	dispense_data.pills_dispensed = 0;
	dispense_data.sub_state = WAIT_FOR_DOSE;
	shared->cur_slot = 0;
	shared->nxt_dispense_stamp = get_absolute_time();
	return true;
}

// Substate machine that handles dispense logic
// Returns the BOOT if all were dispensed, else DISPENSE
state_t dispense(shared_data_t *shared)
{
	switch (dispense_data.sub_state)
	{
		case WAIT_FOR_DOSE:
			dispense_data.sub_state = wait_for_dose(shared, &dispense_data);
			break;
		case TURNING:
			dispense_data.sub_state = turning(shared, &dispense_data);
			break;
		case WAIT_FOR_DROP:
			dispense_data.sub_state = wait_for_drop(shared, &dispense_data);
			break;
		case BLINK:
			dispense_data.sub_state = blink(shared, &dispense_data);
			break;
		case DISPENSE_DONE:
			break; // Empty state to handle it later
	}
	if (dispense_data.sub_state == DISPENSE_DONE)
	{
		clear_event_queue();
		return BOOT;
	}
	return DISPENSE;
}

// Substate function definitions
static dispense_state_t wait_for_dose(shared_data_t *shared, dispense_data_t *dispense_d)
{
	// Wait for nxt dispense time to be reached
	if (!time_reached(shared->nxt_dispense_stamp)) return WAIT_FOR_DOSE;
	// Calculate steps to prevent losing them overtime
	uint32_t steps_to_turn = (shared->cur_slot+ 1) * shared->motor_status.steps_per_rev / SLOT_COUNT
														- (shared->cur_slot * shared->motor_status.steps_per_rev) / SLOT_COUNT;
	clear_event_queue();
	bool started_motor = start_motor(&shared->motor_status, steps_to_turn,
								MOTOR_CW, NORMAL_SPEED);
	if (started_motor) return TURNING;
	return WAIT_FOR_DOSE;
}

static dispense_state_t turning(shared_data_t *shared, dispense_data_t *dispense_d)
{
	update_motor(&shared->motor_status);
	if (is_motor_running(&shared->motor_status)) return TURNING;
	shared->cur_slot++;
	// start the drop timeout to wait for pill drop
	dispense_d->drop_timeout = delayed_by_ms(get_absolute_time(), PILL_DROP_TIME_MS);
	return WAIT_FOR_DROP;
}

// Looks for time interval, if piezo is detected before pill dropped, else empty
static dispense_state_t wait_for_drop(shared_data_t *shared, dispense_data_t *dispense_d)
{
	event_t event;
	if (remove_event(&event))
	{
		if (event == EVENT_PIEZO)
		{
			dispense_d->pills_dispensed++;
			return check_slot(shared); // Successfully dosed pills, go back to waiting
		}
		return WAIT_FOR_DROP;
	}
	if (time_reached(dispense_d->drop_timeout))
	{
		set_led(LED2_PIN, 0);
		return BLINK;
	}
	return WAIT_FOR_DROP;
}

// Checks if current slot is 7, if not delays next dose
static dispense_state_t check_slot(shared_data_t *shared)
{
	// Check if that pill was the last one
	if (shared->cur_slot >= TURN_COUNT) return DISPENSE_DONE;
	// If not, then move time, and wait for next dose
	shared->nxt_dispense_stamp = delayed_by_ms(shared->nxt_dispense_stamp, DOSE_INTERVAL_MS);
	return WAIT_FOR_DOSE;
}

// Blink state when pill is not recognized to have been dropped
static dispense_state_t blink(shared_data_t *shared, dispense_data_t *dispense_d)
{
	if (blink_n_times(LED2_PIN, BLINK_OUT_OF_PILLS))
		return check_slot(shared);
	return BLINK;
}