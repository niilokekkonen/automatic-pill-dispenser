//
// Created by niilo on 12/5/2026.
//

#include "log.h"
#include "pico/stdlib.h"
#include <string.h>
#include "eeprom.h"
#include "storage.h"
#include <stdio.h>

static size_t next_free_slot = 0;
static bool slot_valid = false;

// Reads one entry from log
// Returns false if msg_buf is NULL, n is bigger than LOG entries or msg_buffer is less than pagesize
// Returns true if succeeds
bool read_log_slot(size_t n, uint8_t *msg_buf, size_t msg_buf_len)
{
	if (msg_buf == NULL || n >= LOG_ENTRIES || msg_buf_len == 0) return false;
	if (!storage_read(msg_buf, msg_buf_len, EEPROM_LOG_START_ADDR + n * EEPROM_PAGE_BYTES)) return false;
	msg_buf[msg_buf_len - 1] = '\0';
	return true;
}

// Returns true if a free slot was found, gives the slot_number as ptr
// Else false
bool find_free_slot(size_t *free_slot)
{
	if (free_slot == NULL) return false;
	if (slot_valid)
	{
		*free_slot = next_free_slot;
		return true;
	}
	uint8_t log_buf[EEPROM_PAGE_BYTES];
	for (int i = 0; i < LOG_ENTRIES; i++)
	{
		if (!read_log_slot(i, log_buf, sizeof(log_buf)))
		{
			*free_slot = i; // return free slot number
			next_free_slot = i; // Save next_free_slot
			slot_valid = true;
			return true;
		}
	}
	return false;
}

// Erases the total log
// returns true if successful, false if writing fails
bool erase_log(void)
{
	uint8_t erase_mark = 0x00;
	for (int i= 0; i < LOG_ENTRIES; i++)
	{
		// Writing fails;
		if (!storage_write(&erase_mark, sizeof(erase_mark),
			EEPROM_LOG_START_ADDR + i * EEPROM_PAGE_BYTES))
		{
			slot_valid = false;
			return false;
		}
	}
	next_free_slot = 0;
	slot_valid = true;
	return true;
}

// Writes a message to log
// Returns true if write was successful
// else false
bool log_write(const uint8_t *msg_buf, size_t msg_buf_len)
{
	if (msg_buf == NULL) return false;
	if (msg_buf_len == 0 || msg_buf_len > MAX_LOG_ENTRY_LEN) return false;
	size_t nxt_free_slot = 0;
	bool free_slt_found = find_free_slot(&nxt_free_slot);
	if (!free_slt_found)
	{	// If no free slots erase slots
		bool erased = erase_log();
		if (!erased) return false; // Erasing log failed
		nxt_free_slot = 0;
	}
	if (!storage_write(msg_buf, msg_buf_len,
		EEPROM_LOG_START_ADDR + nxt_free_slot * EEPROM_PAGE_BYTES)) return false;
	if (nxt_free_slot + 1 >= LOG_ENTRIES)
	{
		next_free_slot = 0;
		slot_valid = false;
	}
	else
	{
		next_free_slot = nxt_free_slot + 1;
		slot_valid = true;
	}
	return true;
}

// Prints all log entries
void log_print_all(void)
{
	uint8_t log_buf[EEPROM_PAGE_BYTES];
	for (int i= 0; i < LOG_ENTRIES; i++)
	{
		if (read_log_slot(i, log_buf, sizeof(log_buf)))
		{
			printf("Line %d, MSG: %s\n", i, (char*) log_buf);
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