//
// Created by niilo on 12/5/2026.
//

#include "log.h"
#include "pico/stdlib.h"
#include <string.h>
#include "eeprom.h"
#include "storage.h"


// Validates one log row
// Returns true if valid, else false
// For log to be valid, '\0' has to be after log_buf[0], but before log_buf[62], and pass crc
bool log_is_valid(const uint8_t *log_buf, size_t log_buf_len)
{
	if (log_buf == NULL || log_buf_len < 4) return false; // 4 is minimum bytes for valid log, char + '\0' + 2 bytes of crc
	size_t max_search_len = log_buf_len - 2; // '\0' has to be in idx log - crc bytes
	const uint8_t *null_char_ptr = memchr(log_buf, '\0', max_search_len); // Find NULL
	if (null_char_ptr == NULL || null_char_ptr == log_buf) return false; // no '\0' in log msg or null in buf[0]
	size_t null_idx = null_char_ptr - log_buf; // Get the length of the string
	return crc16(log_buf, null_idx + 3) == 0; // Returns true if CRC checksum is correct, else false.
}

// Creates a log entry with msg + '\0' + CRC msb + CRC lsb
// returns amount of characters written to output buffer
// If none was written returns 0
size_t parse_log_entry(const uint8_t *msg_buf, size_t msg_buf_len, uint8_t *out_msg, size_t out_msg_len)
{
	if (msg_buf == NULL || out_msg == NULL) return 0;
	if (msg_buf_len == 0 || msg_buf_len > MAX_LOG_ENTRY_LEN || out_msg_len < msg_buf_len + 3) return 0;
	memcpy(out_msg, msg_buf, msg_buf_len);
	out_msg[msg_buf_len] = '\0';
	uint16_t crc = crc16(out_msg, msg_buf_len + 1);
	out_msg[msg_buf_len + 1] = (uint8_t) (crc >> 8);
	out_msg[msg_buf_len + 2] = (uint8_t) (crc & 0xff);
	return msg_buf_len + 3;
}

// Reads one entry from log
// Returns false if msg_buf is NULL, n is bigger than LOG entries or msg_buffer is less than pagesize
// Returns true if succeeds
bool read_log_slot(size_t n, uint8_t *msg_buf, size_t msg_buf_len)
{
	if (msg_buf == NULL || n >= LOG_ENTRIES) return false;
	if (msg_buf_len < EEPROM_PAGE_BYTES) return false;
	if (!read_n_bytes(i2c0, EEPROM_ADDR, n * EEPROM_PAGE_BYTES, msg_buf, EEPROM_PAGE_BYTES)) return false;
	return true;
}

// Returns true if a free slot was found, gives the slot_number as ptr
// else false, read_failed lsb = 1 if failed, 0 if worked
bool find_free_slot(size_t *free_slot, uint8_t *read_failed)
{
	if (free_slot == NULL || read_failed == NULL) return false;
	*read_failed = 0;
	uint8_t log_buf[EEPROM_PAGE_BYTES];
	for (int i = 0; i < LOG_ENTRIES; i++)
	{
		if (!read_log_slot(i, log_buf, sizeof(log_buf)))
		{
			*read_failed = 1; // Failed to read EEPROM,
			return false;
		}
		if (!log_is_valid(log_buf, sizeof(log_buf))) // Found first free slot
		{
			*free_slot = i; // return free slot number
			return true;
		}
	}
	return false;
}

// Erases the total log
// returns true if successful, false if writing fails
bool erase_log(void)
{
	for (int i= 0; i < LOG_ENTRIES; i++)
	{
		// Writing fails;
		if (!write_byte(i2c0, EEPROM_ADDR, i * EEPROM_PAGE_BYTES, 0x00)) return false;
	}
	return true;
}

// Writes a message to log
// Returns true if write was successful
// else false
bool log_write(const uint8_t *msg_buf, size_t msg_buf_len)
{
	if (msg_buf == NULL) return false;
	size_t nxt_free_slot = 0;
	uint8_t read_failed = 0;
	uint8_t log_buf[EEPROM_PAGE_BYTES];
	size_t log_entry = parse_log_entry(msg_buf, msg_buf_len, log_buf, EEPROM_PAGE_BYTES);
	if (log_entry == 0) return false; // Couldn't parse msg
	bool free_slt_found = find_free_slot(&nxt_free_slot, &read_failed);
	if (!free_slt_found)
	{	// If no free slots erase slots
		if (read_failed & 1) return false; // EEPROM READ Failed
		bool erased = erase_log();
		if (!erased) return false; // Erasing log failed
		nxt_free_slot = 0;
	}
	if (!write_n_bytes(i2c0, EEPROM_ADDR, nxt_free_slot * EEPROM_PAGE_BYTES, log_buf, log_entry))
		return false;
	else return true;
}

// Prints all log entries
void log_print_all(void)
{
	uint8_t log_buf[EEPROM_PAGE_BYTES];
	for (int i= 0; i < LOG_ENTRIES; i++)
	{
		if (read_log_slot(i, log_buf, sizeof(log_buf)))
		{
			if (log_is_valid(log_buf, EEPROM_PAGE_BYTES)) printf("Line %d, MSG: %s\n", i, (char *) log_buf);
			else return;
		}
		else return;
	}
}

// Collects characters from stdin without blocking.
// Call every loop round. Keeps state in buf/index/overflow between calls.
// Returns true when a full line is ready in buf ('\0' terminated, CR/LF removed).
// If the line was longer than the buffer, *overflow is true. The caller resets it after handling.
bool poll_line(char *buf, size_t size, size_t *index, bool *overflow)
{
	if (buf == NULL || index == NULL || overflow == NULL || size < 2) return false;
	bool line_done = false;
	int c;
	while (!line_done && (c = getchar_timeout_us(0)) != PICO_ERROR_TIMEOUT)
	{
		if (c == '\r' || c == '\n')
		{
			// Empty line (LF after CR) does nothing
			if (*index > 0 || *overflow)
			{
				buf[*index] = '\0';
				*index = 0;
				line_done = true;
			}
		}
		else if (*index < size - 1) buf[(*index)++] = (char) c;
		else *overflow = true; // Line too long, drop the rest until line end
	}
	return line_done;
}

// Interprets a command line. Writes the command to *cmd.
// Returns CMD_PARSE_OK if the line is "read" or "erase", else CMD_PARSE_UNKNOWN
cmd_parse_res_t parse_command(const char *line, command_t *cmd)
{
	if (line == NULL || cmd == NULL) return CMD_PARSE_UNKNOWN;
	*cmd = CMD_NONE;
	if (strcmp(line, "read") == 0) *cmd = CMD_READ;
	else if (strcmp(line, "erase") == 0) *cmd = CMD_ERASE;
	else return CMD_PARSE_UNKNOWN;
	return CMD_PARSE_OK;
}