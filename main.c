#include <pico/stdio.h>

#include "buttons.h"
#include "events.h"
#include "input.h"
#include "leds.h"
#include "states.h"
#include "stdio.h"
#include "motor.h"

int main ()
{
    shared_data_t shared_data = {.cur_state = BOOT};
    stdio_init_all();
    init_events();
    init_buttons(BTN_MASK);
    init_leds(LED_MASK);
    init_motor();
    init_input();
    while (true)
    {
        switch (shared_data.cur_state)
        {
        case BOOT:
            shared_data.cur_state = boot(); // Update the state if btn pressed
            break;
        case CALIB:
            printf("Moved to calib\n");
            shared_data.cur_state = calib(&shared_data);
            break;
        case DISPENSE:
            // TODO: Dispense state, break into smaller states
            break;
        }
    }
}