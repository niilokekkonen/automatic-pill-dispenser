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
	if (msg_buf == NULL || n >= LOG_ENTRIES || msg_buf_len < LOG_MSG_BUF) return false;
	if (!storage_read(msg_buf, LOG_MSG_BUF, EEPROM_LOG_START_ADDR + n * EEPROM_PAGE_BYTES)) return false;
	msg_buf[LOG_MSG_BUF - 1] = '\0';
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
	if (msg_buf_len == 0 || msg_buf_len > LOG_MSG_BUF) return false;
	size_t nxt_free_slot = 0;
	bool free_slt_found = find_free_slot(&nxt_free_slot);
	if (!free_slt_found)
	{	// If no free slots erase slots
		bool erased = erase_log();
		if (!erased) return false; // Erasing log failed
		
		nxt_free_slot = 0;
	}
	uint8_t buf[LOG_MSG_BUF] = {0}; // Create 0 buffer
	memcpy(buf, msg_buf, msg_buf_len); // Copy message to log
	if (!storage_write(buf, sizeof(buf),
		EEPROM_LOG_START_ADDR + nxt_free_slot * EEPROM_PAGE_BYTES)) return false;
	if (nxt_free_slot + 1 >= LOG_ENTRIES)
	{
		next_free_slot = 0;
		slot_valid = false;
	}else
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