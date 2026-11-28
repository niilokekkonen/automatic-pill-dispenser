#ifndef PIEZO_H
#define PIEZO_H

#include "pico/stdlib.h"

#define PIEZO_PIN 27
#define PIEZO_DEBOUNCE_US 150000

void init_piezo(void);

#endif
