//
// Created by niilo on 11/27/2026.
//

#ifndef MOLLY_MACHINE_EVENTS_H
#define MOLLY_MACHINE_EVENTS_H
#include <stdbool.h>
#include "pico/util/queue.h"
#define EVENT_QUEUE_SIZE 32


typedef enum
{
	EVENT_SW0,
	EVENT_SW1,
	EVENT_PIEZO,
	EVENT_NONE
} event_t;



void init_events(void);
bool add_event(event_t event);
bool remove_event(event_t *event);
void clear_event_queue(void);


#endif //MOLLY_MACHINE_EVENTS_H
