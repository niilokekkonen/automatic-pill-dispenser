//
// Created by niilo on 12/7/2026.
//

#ifndef MOLLY_MACHINE_COMMANDS_H
#define MOLLY_MACHINE_COMMANDS_H
#include "pico/stdlib.h"
#include "saved_data.h"

typedef enum
{
	CMD_NONE,
	CMD_READ, // Reads log
	CMD_ERASE,
	CMD_READ_STATE // Reads device state
 } command_t;

typedef enum
{
	CMD_PARSE_OK,
	CMD_PARSE_UNKNOWN,
 } cmd_parse_res_t;

bool poll_line(char *buf, size_t size, size_t *index, bool *overflow);
cmd_parse_res_t parse_command(const char *line, command_t *cmd);
void read_console_commands(const saved_data_t *saved);
void print_state(const saved_data_t *saved);


#endif //MOLLY_MACHINE_COMMANDS_H
