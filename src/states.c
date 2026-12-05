//
// Created by niilo on 11/27/2026.
//
#include "states.h"

#include "calib.h"
#include "events.h"
#include "leds.h"
#include "pico/time.h"
#include "stdio.h"
#include "recovery.h"
#include "storage.h"
#include "saved_data.h"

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

// Recovery after power loss during dispense
// Centers the wheel on the opto fork, moves it
// to correct slot and resumes dispensing:

// Assumptions recovery() makes about dispense:
// EEPROM record:
// - It is saved BEFORE start_motor() of every turn, with turning = 1 and the OLD cur_slot
// - It is saved when the turn ends (cur_slot already increased), with turning = 0 and
//   dispense_state = WAIT_FOR_DROP
// - It is saved when the pill drop has been handled, with dispense_state = WAIT_FOR_DOSE
//   and the updated pills_dispensed
// - correct Slot is N * steps_per_rev / SLOT_COUNT steps CW from the calibration slot (fork center)
//   and slot 8 is the same place as slot 0
state_t recovery(shared_data_t *shared)
{
	// Copy of the record that is read from EEPROM
	saved_data_t saved;
	// Drop old button and piezo events
	clear_event_queue();
	printf("[RECOVERY 1] reading saved data\n");
	// Read the record, the CRC is checked inside storage_read
	if (!storage_read(&saved, sizeof(saved), EEPROM_SAVED_START_ADDR))
	{
		printf("[RECOVERY] EEPROM read failed, going to boot\n");
		return BOOT;
	}
	// One slot further if the power was lost in the middle of a turn
	uint8_t target_slot = saved.cur_slot + saved.turning;
	// Restore the values that init_dispense() normally sets up
	shared->motor_status.steps_per_rev = saved.steps_per_rev;
	shared->motor_status.offset = saved.offset;
	printf("[RECOVERY 2] starting recovery_calib\n");
	// Find the fork and move to its center, this is the calibration slot
	recovery_calib(shared);
	// Slot 8 is the same place as the center, so the modulo gives 0 steps for it
	uint32_t steps_to_slot = (uint32_t) (target_slot % SLOT_COUNT) * saved.steps_per_rev / SLOT_COUNT;
	printf("[RECOVERY 3] moving %u steps to slot %u\n", steps_to_slot, target_slot);
	// Drop events from the sweep, a pill dropping during the move will still be seen
	clear_event_queue();
	// No move needed when the target is the calibration slot, start_motor refuses 0 steps
	if (steps_to_slot > 0)
	{
		start_motor(&shared->motor_status, steps_to_slot, MOTOR_CW, NORMAL_SPEED);
		// Wait until the wheel has reached the slot
		while (is_motor_running(&shared->motor_status))
		{
			update_motor(&shared->motor_status);
		}
	}
	// Wheel is now at the target slot
	shared->cur_slot = target_slot;
	dispense_data.pills_dispensed = saved.pills_dispensed;
	bool wait_for_pill = saved.turning || saved.dispense_state == WAIT_FOR_DROP;
	if (wait_for_pill)
	{
		// Queued piezo events are counted by wait_for_drop, no pill in time = blink
		dispense_data.sub_state = WAIT_FOR_DROP;
		dispense_data.drop_timeout = delayed_by_ms(get_absolute_time(), PILL_DROP_TIME_MS);
		// check_slot() adds one dose interval (30 s) to this after the drop
		shared->nxt_dispense_stamp = get_absolute_time();
	}
	else
	{
		// Wheel was resting, wait one full interval (30 s) before the next dose
		dispense_data.sub_state = WAIT_FOR_DOSE;
		shared->nxt_dispense_stamp = delayed_by_ms(get_absolute_time(), DOSE_INTERVAL_MS);
	}
	printf("[RECOVERY 4] done, resuming dispense\n");
	return DISPENSE;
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