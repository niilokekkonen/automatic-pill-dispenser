//
// Created by niilo on 11/27/2026.
//

#ifndef MOLLY_MACHINE_STATES_H
#define MOLLY_MACHINE_STATES_H
#include <stdint.h>
#include "motor.h"
#include "saved_data.h"

// Dispense state constants
#define PILL_DROP_TIME_MS 200 // Approximated using s = 1/2gt^2 (solved for t)
#define DOSE_INTERVAL_MS 30000 // ms, interval between doses
#define SLOT_COUNT 8 // Slots in the wheel
#define TURN_COUNT 7 // one is used for calibration

#define LED_ON 1
#define LED_OFF 0


// States for whole machine
typedef enum state_t
{
	BOOT,
	CALIB,
	WAIT_AFTR_CALIB,
	DISPENSE,
	RECOVERY,
} state_t;

// Substates for dispense logic
typedef enum dispense_state_t
{
	WAIT_FOR_DOSE,
	TURNING,
	WAIT_FOR_DROP,
	BLINK,
	DISPENSE_DONE, // For exiting substate machine
	INIT
} dispense_state_t;

// Shared data on higher state machine
typedef struct shared_data
{
	state_t cur_state;
	uint8_t cur_slot; // 0-7 indicates the position of the dispense wheel
	absolute_time_t nxt_dispense_stamp; // timestamp for next dispense time
	motor_state_t motor_status;
	bool lora_joined;
} shared_data_t;


state_t boot(shared_data_t *shared);
state_t calib(shared_data_t *shared);
state_t wait_aftr_calib(void);

state_t dispense(shared_data_t *shared);
bool init_dispense(shared_data_t *shared);
state_t recovery(shared_data_t *shared); // added recovery state
void print_saved_data(void);
const char *state_to_str(state_t state);
bool load_device_data(saved_data_t *dev_conf);

#endif //MOLLY_MACHINE_STATES_H
