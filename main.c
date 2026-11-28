#include <pico/stdio.h>

#include "buttons.h"
#include "events.h"
#include "input.h"
#include "leds.h"
#include "states.h"
#include "stdio.h"
#include "motor.h"
#include "init.h"
#include "piezo.h"
#include "pico/time.h"

static void init_inp_out(void);

int main ()
{
    shared_data_t shared_data = {
        .cur_state = BOOT,
        .motor_status = {
            .direction = MOTOR_CW
        }
    };
    stdio_init_all();
    init_inp_out();
    printf("piezo init: func=%d dir=%d pu=%d val=%d\n",
       gpio_get_function(PIEZO_SENSOR_GPIO),
       gpio_get_dir(PIEZO_SENSOR_GPIO),
       gpio_is_pulled_up(PIEZO_SENSOR_GPIO),
       gpio_get(PIEZO_SENSOR_GPIO));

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

static void init_inp_out(void)
{
    init_events();
    init_buttons(BTN_MASK);
    init_leds(LED_MASK);
    init_motor();
    init_input();
    init_piezo();

}