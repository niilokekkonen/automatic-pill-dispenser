//
// Created by niilo on 11/27/2026.
//

#ifndef MOLLY_MACHINE_EVENTS_H
#define MOLLY_MACHINE_EVENTS_H
#include <stdbool.h>
#include "pico/util/queue.h"
#define QUEUE_SIZE 32


typedef enum
{
	EVENT_SW0,
	EVENT_SW1,
	EVENT_PIEZO,

} event_t;


void clear_event_queue(void);
void init_events(void);
bool add_event(event_t event);
bool remove_event(event_t *write_event);


#endif //MOLLY_MACHINE_EVENTS_H
