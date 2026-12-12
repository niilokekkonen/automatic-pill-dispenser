//
// Created by niilo on 12/3/2026.
//
#include "storage.h"
#include "eeprom.h"
#include <string.h>
static void separate_bytes(uint16_t value, uint8_t *msb, uint8_t *lsb);
static void merge_bytes(uint16_t *value, uint8_t msb,  uint8_t lsb);
static bool record_fits(uint16_t address, size_t data_len);

// Reads data to *data[data_len], from address
// Returns true if successfully read
// else false
bool storage_read(void *data, size_t data_len, uint16_t address)
{
	if (data == NULL) return false;
	if (!record_fits(address, data_len)) return false;
	uint8_t temp_buf[EEPROM_PAGE_BYTES];
	if (read_n_bytes(i2c0, EEPROM_ADDR, address, temp_buf, data_len + 2))
	{
		// Calculating the data crc checksum
		uint16_t calc_crc = crc16(temp_buf, data_len);
		uint16_t parsed_crc = 0;
		// Taking the stored crc checksum
		merge_bytes(&parsed_crc, temp_buf[data_len], temp_buf[data_len + 1]);
		if (calc_crc == parsed_crc)
		{
			memcpy(data, temp_buf, data_len); // If matched write data to *data
			return true;
		}
		return false; // crc was not correct
	} return false;
}

// writes data to *data[data_len], from address
// Returns true if successfully wrote
// else false
bool storage_write(const void *data, size_t data_len, uint16_t address)
{
	if (data == NULL) return false;
	if (!record_fits(address, data_len)) return false;
	uint8_t temp_buf[EEPROM_PAGE_BYTES];
	memcpy(temp_buf, data, data_len);
	uint16_t data_crc = crc16(temp_buf, data_len);
	separate_bytes(data_crc, &temp_buf[data_len], &temp_buf[data_len + 1]);
	return write_n_bytes(i2c0, EEPROM_ADDR, address, temp_buf, data_len + 2);
}

// Separates uint16_t value to msb, and lsb
static void separate_bytes(uint16_t value, uint8_t *msb,  uint8_t *lsb)
{
	if (msb != NULL) *msb = value >> 8;
	if (lsb != NULL) *lsb = value & 0xFF;
}

// Merges  most significant byte, and least significant byte to a uint16_t type
static void merge_bytes(uint16_t *value, uint8_t msb,  uint8_t lsb)
{
	if (value != NULL) *value = ((uint16_t) msb << 8) | (uint16_t) lsb;
}

// Checks if data_len bytes + 2 crc bytes fit in one page
// Without exceeding page size, or total EEPROM size
// Returns true if fits, else false
static bool record_fits(uint16_t address, size_t data_len)
{
	if (data_len == 0
		||
		data_len + 2 > EEPROM_PAGE_BYTES // Check that one struct fits in one page
		||
		(uint32_t) address + data_len + 2 > EEPROM_BYTES  // Check that the record doesn't go past EEPROM limit
		||
		address % EEPROM_PAGE_BYTES + data_len + 2 > EEPROM_PAGE_BYTES) return false; // doesn't cross 64 byte page lim
	return true;
}