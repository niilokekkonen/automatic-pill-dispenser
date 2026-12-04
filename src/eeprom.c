//
// Created by niilo on 12/2/2026.
#include <stdint.h>

#include "eeprom.h"

#include <string.h>

#include "pico/stdlib.h"


// Initializes I2C, and SDA/SCL pins for I2C
void setup_i2c(i2c_inst_t *i2c, uint bitrate, uint8_t sda_pin, uint8_t scl_pin)
{
	i2c_init(i2c, bitrate);
	gpio_set_function(sda_pin, GPIO_FUNC_I2C);
	gpio_set_function(scl_pin, GPIO_FUNC_I2C);
	gpio_pull_up(sda_pin);
	gpio_pull_up(scl_pin);
}

// Reads n amount of bytes from EEPROM through I2C
// Returns true if read was successful, else false
// Saves read data to dest_arr[dest_len], dest_len = amount of bytes to read
bool read_n_bytes(i2c_inst_t *i2c, uint8_t device_addr, uint16_t r_addr, uint8_t *dest_arr, size_t dest_len)
{
	if (dest_arr == NULL)	return false; // Necessary safety measures
	if (dest_len == 0)	return false;
	if ((uint32_t) r_addr + dest_len > EEPROM_BYTES) return false;
	uint8_t msb = r_addr >> 8;
	uint8_t lsb = r_addr & 0xFF;
	uint8_t addr_buf[R_ADDR_LEN] = {msb, lsb};
	int returned_vals = i2c_write_timeout_us(i2c, device_addr, addr_buf,
		R_ADDR_LEN, true, I2C_TIMEOUT_US);
	if (returned_vals != R_ADDR_LEN) return false; // Couldn't open connection to EEPROM
	int read_vals = i2c_read_timeout_us(i2c, device_addr, dest_arr, dest_len,
		false, I2C_TIMEOUT_US);
	if (read_vals < 0) return false; // Read error, PICO_ERROR_TIMEOUT/GENERIC ERROR
	return (size_t) read_vals == dest_len;
}

// Writes n amount of bytes to EEPROM through I2C, src_len = amount of bytes
// Returns true if write was successful
// Returns false if writing stops abruptly, src_arr is NULL or len is zero
// Writes values from src_arr to EEPROM
bool write_n_bytes(i2c_inst_t *i2c, uint8_t device_addr, uint16_t w_addr, const uint8_t *src_arr, size_t src_len)
{
	if (src_arr == NULL)	return false; // Necessary safety measures
	if (src_len == 0)	return false;
	if ((uint32_t) w_addr + src_len > EEPROM_BYTES) return false;
	while (src_len > 0)
	{
		uint8_t msb = w_addr >> 8;
		uint8_t lsb = w_addr & 0xFF;
		uint16_t space_left = EEPROM_PAGE_BYTES - w_addr % EEPROM_PAGE_BYTES;
		// if src_len is smaller than the space left, write src_len amount of bytes, else space_left amount.
		size_t chunk_size = src_len < space_left ? src_len : space_left;
		uint8_t data_chunk[EEPROM_PAGE_BYTES + 2] = {msb, lsb};
		memcpy(data_chunk + 2, src_arr, chunk_size);
		// chunk_size + 2 is for the msb/lsb
		int bytes_written = i2c_write_timeout_us(i2c, device_addr,
			data_chunk, chunk_size + 2, false, I2C_TIMEOUT_US);
		if (bytes_written < 0) return false;  // write error, PICO_ERROR_TIMEOUT/GENERIC ERROR
		if ((size_t) bytes_written != chunk_size + 2) return false;
		sleep_ms(WR_SLEEP_TIME_MS);
		src_len -= chunk_size;
		w_addr += chunk_size;
		src_arr += chunk_size;
	}
	return true;
}

// Calculates and returns CRC checksum
uint16_t crc16(const uint8_t *data_p, size_t length)
{
	uint8_t x;
	uint16_t crc = 0xFFFF;
	while (length--)
	{
		x = crc >> 8 ^ *data_p++;
		x ^= x >> 4;
		crc = (crc << 8) ^ (uint16_t) (x << 12) ^ (uint16_t) (x << 5) ^ (uint16_t) x;
	}
	return crc;
}