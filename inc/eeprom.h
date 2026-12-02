//
// Created by niilo on 12/2/2026.
//

#ifndef MOLLY_MACHINE_EEPROM_H
#define MOLLY_MACHINE_EEPROM_H
#include "pico/stdlib.h"
#include "states.h"
#include "hardware/i2c.h"

// I2C constants
#define I2C0_SDA_PIN 16
#define I2C0_SCL_PIN 17
#define I2C_BITRATE_HZ (100 * 1000) // 100 kHz
#define I2C_TIMEOUT_US 50000 // 50ms, to wait for EEPROM to answer

// EEPROM constants
#define EEPROM_LOG_START_ADDR 0x00 // Start from beginning
#define EEPROM_LOG_END_ADDR 0xFF // TODO: ENTER ADDR when known

#define EEPROM_SAVED_START_ADDR 0xFF
#define EEPROM_SAVED_END_ADDR 0x7FFF // Last EEPROM address reserved for device data

#define EEPROM_BYTES 32768
#define EEPROM_PAGE_BYTES 64
#define WR_SLEEP_TIME_MS 100
#define R_ADDR_LEN 2


typedef struct
{
	state_t main_state;
	dispense_state_t dispense_state;
	int16_t offset;
	uint16_t steps_per_rev;
	bool turning;
	uint8_t cur_slot;
	uint8_t pills_dispensed;
}saved_data_t;

void setup_i2c(i2c_inst_t *i2c, uint bitrate, uint8_t sda, uint8_t scl);


#endif //MOLLY_MACHINE_EEPROM_H
