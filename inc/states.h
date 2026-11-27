//
// Created by niilo on 11/27/2026.
//

#ifndef MOLLY_MACHINE_STATES_H
#define MOLLY_MACHINE_STATES_H
#include <stdint.h>

#include "pico/util/queue.h"

#define QUEUE_SIZE 32

typedef enum state_t
{
	BOOT,
	CALIB,
	DISPENSE,
} state_t;

typedef struct shared_data
{
	state_t cur_state;
	queue_t event_queue;
	uint8_t cur_slot; // 0-7 indicates the position of the dispense wheel
	uint8_t seq_idx; // motor sequence index
	uint32_t nxt_dispense_stamp; // timestamp for next dispense time
	uint16_t steps_per_rev; // steps per one revolution
	uint16_t offset; // Offset from calib
}	shared_data_t;

void boot(uint16_t led_pin);

#endif //MOLLY_MACHINE_STATES_H
