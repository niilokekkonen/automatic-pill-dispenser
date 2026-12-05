//
// Created by niilo on 12/5/2026.
//

#ifndef MOLLY_MACHINE_LOG_H
#define MOLLY_MACHINE_LOG_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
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
#define LOG_ENTRIES 256 // Amount of log entries reserved in EEPROM
#define LOG_MSG_BUF (MAX_LOG_ENTRY_LEN + 1) // Reserve space for '\0'

// Constants for log Messages
#define BOOT_LABEL "Boot"
#define CHANGE_LABEL "Change"
#define RECOVERY_LABEL "Recovery"

#define STATE_BOOT "BOOT"
#define STATE_CALIB "CALIB"
#define STATE_WAIT_AFTR_CALIB "WAIT_AFTR_CALIB"
#define STATE_DISPENSE "DISPENSE"
#define STATE_RECOVERY "RECOVERY"

#define EVENT_PILL_DISPENSED "Pill dispensed"
#define EVENT_PILL_NOT_DISPENSED "Pill not dispensed"
#define EVENT_DISPENSER_EMPTY "Dispenser empty"


bool read_log_slot(size_t n, uint8_t *msg_buf, size_t msg_buf_len);
bool find_free_slot(size_t *free_slot);
bool erase_log(void);
bool log_write(const uint8_t *msg_buf, size_t msg_buf_len);
void log_print_all(void);
bool poll_line(char *buf, size_t size, size_t *index, bool *overflow);
cmd_parse_res_t parse_command(const char *line, command_t *cmd);

#endif //MOLLY_MACHINE_LOG_H
