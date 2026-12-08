//
// Created by niilo on 12/3/2026.
//

#ifndef MOLLY_MACHINE_STORE_H
#define MOLLY_MACHINE_STORE_H
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#include "saved_data.h"

// Memory addresses in EEPROM
// EEPROM addresses reserved for log messages
#define EEPROM_LOG_START_ADDR 0x00 // Start from beginning
#define EEPROM_LOG_END_ADDR 0x3FFF

// EEPROM addresses reserved for device data (device_data_t struct)
#define DEVICE_STATE_START_ADDR 0x7FC0
#define DEVICE_STATE_END_ADDR 0x7FFF


bool storage_read(void *data, size_t data_len, uint16_t address);
bool storage_write(const void *data, size_t data_len, uint16_t address);


#endif //MOLLY_MACHINE_STORE_H
