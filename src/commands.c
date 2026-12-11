//
// Created by niilo on 12/7/2026.
//

#include "../inc/commands.h"
#include "log.h"
#include <stdio.h>
#include <string.h>
#include "saved_data.h"
#include "states.h"
#include "storage.h"


// Collects characters from stdin without blocking
// Call every loop round. Keeps state in buf/index/overflow between calls
// Returns true when a full line is ready in buf ('\0' terminated, CR/LF removed)
// If the line was longer than the buffer, *overflow is true. The caller resets it after handling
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
// Returns CMD_PARSE_OK if the line is "read", "state" or "erase", else CMD_PARSE_UNKNOWN
cmd_parse_res_t parse_command(const char *line, command_t *cmd)
{
	if (line == NULL || cmd == NULL) return CMD_PARSE_UNKNOWN;
	*cmd = CMD_NONE;
	if (strcmp(line, "read") == 0) *cmd = CMD_READ;
	else if (strcmp(line, "erase") == 0) *cmd = CMD_ERASE;
	else if (strcmp(line, "state") == 0) *cmd = CMD_READ_STATE;
	else return CMD_PARSE_UNKNOWN;
	return CMD_PARSE_OK;
}

// Reads console for commands, to read EEPROM state
void read_console_commands(void)
{
	static char line_buf[CMD_BUF];
	static size_t line_idx = 0;
	static bool line_overflow = false;
	command_t cmd;
	if (!poll_line(line_buf, CMD_BUF, &line_idx, &line_overflow)) return;

	if (line_overflow)
	{
		printf("Command too long\n");
		line_overflow = false;
		return;
	}
	if (parse_command(line_buf, &cmd)  == CMD_PARSE_OK)
	{
		if (cmd == CMD_READ) log_print_all();
		if (cmd == CMD_ERASE)
		{
			if (erase_log()) printf("Log erased\n");
			else printf("Failed to erase log\n");
		}
		if (cmd == CMD_READ_STATE) print_state();
	}
	else printf("Unknown command\nCommands: read, erase, state\n");
}

// Prints device state after loading it from EEPROM
void print_state(void)
{
	saved_data_t check_data;
	if (!load_device_data(&check_data))
	{
		printf("Failed to load device data\n");
		return; // prevent garbage. 
	}
	printf("----SAVED STATE------\n");
	printf("offset = %d\n", check_data.offset);
	printf("steps_per_rev = %u\n", check_data.steps_per_rev);
	printf("main_state = %u\n", check_data.main_state);
	printf("dispense_state = %u\n", check_data.dispense_state);
	printf("turning = %u\n", check_data.turning);
	printf("cur_slot = %u\n", check_data.cur_slot);
	printf("pills_dispensed = %u\n", check_data.pills_dispensed);
}