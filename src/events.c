//
// Created by niilo on 11/27/2026.
//
#include "events.h"
#include "pico/util/queue.h"

// Static queue to hold interrupt events
static queue_t event_queue;

// Init queue for irq handler
void init_events(void)
{
	queue_init(&event_queue, sizeof(event_t), EVENT_QUEUE_SIZE);
}

// Tries to add event to queue
// Returns true if succeeds else false
bool add_event(event_t event)
{
	return queue_try_add(&event_queue, &event);
}

// Tries to remove an event from queue
// Returns true if queue had something else false
bool remove_event(event_t *write_event)
{
	return queue_try_remove(&event_queue, write_event);
}

// Clears event queue
void clear_event_queue(void)
{
	event_t event = EVENT_NONE; // Trash value required by sdk func
	while (queue_try_remove(&event_queue, &event));
}