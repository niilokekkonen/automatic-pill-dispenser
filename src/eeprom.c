//
// Created by niilo on 12/2/2026.
#include <stdint.h>

#include "hardware/i2c.h"
#include "pico/stdlib.h"


// Initializes I2C, and SDA/SCL pins for I2C
void setup_i2c(i2c_inst_t *i2c, uint bitrate, uint8_t sda_pin, uint8_t scl_pin)
{
	i2c_init(i2c, bitrate);
	gpio_set_function(sda_pin, GPIO_FUNC_I2C);
	gpio_set_function(scl_pin, GPIO_FUNC_I2C);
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