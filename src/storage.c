//
// Created by niilo on 12/3/2026.
//
#include "storage.h"
#include "eeprom.h"
#include <string.h>
static void separate_bytes(uint16_t value, uint8_t *msb, uint8_t *lsb);


// Reads data to *data[data_len], from address
// Returns true if successfully read
// else false
bool eeprom_read(void *data, size_t data_len, uint16_t address)
{
}

// writes data to *data[data_len], from address
// Returns true if successfully wrote
// else false
bool eeprom_write(const void *data, size_t data_len, uint16_t address)
{
	if (data == NULL)
		return false;
	if (data_len > 0 && data_len + 2 > EEPROM_PAGE_BYTES)
		return false;
	uint8_t temp_buf[EEPROM_PAGE_BYTES];
	memcpy(temp_buf, data, data_len);
	uint16_t data_crc = crc16(data, data_len);
	separate_bytes(data_crc, &temp_buf[data_len], &temp_buf[data_len + 1]);
	return write_n_bytes(i2c0, EEPROM_ADDR, address, temp_buf, data_len + 2);
}

// Separates uint16_t value to msb, and lsb
static void separate_bytes(uint16_t value, uint8_t *msb,  uint8_t *lsb)
{
	if (msb != NULL)
		*msb = value >> 8;
	if (lsb != NULL)
		*lsb = value & 0xFF;
}