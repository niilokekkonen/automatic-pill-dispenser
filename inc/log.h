//
// Created by niilo on 12/5/2026.
//

#ifndef MOLLY_MACHINE_LOG_H
#define MOLLY_MACHINE_LOG_H

typedef enum
{
	CMD_NONE,
	CMD_READ,
	CMD_ERASE
 } command_t;

typedef enum
{
	CMD_PARSE_OK,
	CMD_PARSE_UNKNOWN,
 } cmd_parse_res_t;

#define MAX_LOG_ENTRY_LEN 61 // Maximum amount of characters per log entry
#define LOG_ENTRIES 32 // Amount of log entries reserved in EEPROM

#endif //MOLLY_MACHINE_LOG_H
