#include <pico/stdio.h>
#include "buttons.h"
#include "commands.h"
#include "events.h"
#include "input.h"
#include "leds.h"
#include "states.h"
#include "stdio.h"
#include "motor.h"
#include "eeprom.h"
#include "init.h"
#include "log.h"
#include "lora.h"
#include "piezo.h"

static void init_inp_out(void);

int main()
{
    shared_data_t shared_data = {
        .cur_state = BOOT,
        .motor_status = {
            .direction = MOTOR_CW,
        }
    };
    stdio_init_all();
    init_inp_out();
    state_t prev_state = WAIT_AFTR_CALIB;

    printf("piezo init: func=%d dir=%d pu=%d val=%d\n",
           gpio_get_function(PIEZO_PIN),
           gpio_get_dir(PIEZO_PIN),
           gpio_is_pulled_up(PIEZO_PIN),
           gpio_get(PIEZO_PIN));

    while (true)
    {
        state_t cur_state = shared_data.cur_state;

        read_console_commands(); // Read console commands to read data from EEPROM
        switch (cur_state)
        {
        case BOOT:
            if (cur_state != prev_state)
            {
                //send_cur_state(cur_state);
                prev_state = cur_state;
            }
            shared_data.cur_state = boot(&shared_data); // Update the state if btn pressed
            if (shared_data.cur_state == CALIB) clear_event_queue();
            break;
        case CALIB:
            if (cur_state != prev_state)
            {
                //send_cur_state(cur_state);
                prev_state = cur_state;
            }
            shared_data.cur_state = calib(&shared_data);
            break;
        case WAIT_AFTR_CALIB:
            if (cur_state != prev_state)
            {
                //send_cur_state(cur_state);
                prev_state = cur_state;
                clear_event_queue();
            }
            shared_data.cur_state = wait_aftr_calib();
            cur_state = shared_data.cur_state;
            if (cur_state == DISPENSE && !init_dispense(&shared_data))
            {
                clear_event_queue();
                shared_data.cur_state = BOOT; // If dispense init failed then go back to boot
            }
            break;
        case DISPENSE:
            if (cur_state != prev_state)
            {
                absolute_time_t before_lora = get_absolute_time();
                //send_cur_state(cur_state);
                int64_t lora_us = absolute_time_diff_us(before_lora, get_absolute_time());
                if (lora_us > 0)
                {
                    shared_data.nxt_dispense_stamp = delayed_by_us(shared_data.nxt_dispense_stamp, lora_us);
                }
                prev_state = cur_state;
            }
            shared_data.cur_state = dispense(&shared_data);
            break;
        case RECOVERY:
            if (cur_state != prev_state)
            {
                //send_cur_state(cur_state);
                prev_state = cur_state;
            }
            shared_data.cur_state = recovery(&shared_data);
            break;
        }
    }
}

// Init all input and output
static void init_inp_out(void)
{
    init_events();
    init_buttons(BTN_MASK);
    init_leds(LED_MASK);
    init_optofork();
    init_motor();
    init_piezo();
    setup_i2c(i2c0, I2C_BITRATE_HZ, I2C0_SDA_PIN, I2C0_SCL_PIN);
    init_input();
    //start_lora();
}
