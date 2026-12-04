//
// Created by niilo on 12/4/2026.
//

#ifndef MOLLY_MACHINE_SAVED_DATA_H
#define MOLLY_MACHINE_SAVED_DATA_H
#include "pico/stdlib.h"

typedef struct
{
	int16_t offset;
	uint16_t steps_per_rev;
	uint8_t main_state; // state_t enum value
	uint8_t dispense_state; // dispense_state_t enum value
	uint8_t turning; // turning = 1, true, = 0 false
	uint8_t cur_slot; // 0 <-> 7
	uint8_t pills_dispensed;
}saved_data_t;


#endif //MOLLY_MACHINE_SAVED_DATA_H
