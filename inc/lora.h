// Created by Jasper on 2.12.2026

#ifndef LORA_H
#define LORA_H

#include <stdbool.h>
#include "states.h"

bool send_message(const char *message);
bool send_cur_state(state_t state);
bool start_lora(void);

#endif