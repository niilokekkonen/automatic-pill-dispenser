#include <pico/stdio.h>
#include "buttons.h"
#include "events.h"
#include "input.h"
#include "leds.h"
#include "states.h"
#include "stdio.h"
#include "motor.h"
#include "eeprom.h"
#include "init.h"
#include "lora.h"
#include "piezo.h"

#include "storage.h"
#include "saved_data.h"

// TEST ONLY, values of the fake record, change them between runs
#define TEST_STEPS_PER_REV 4096
#define TEST_CUR_SLOT 2
#define TEST_TURNING 0
// WAIT_FOR_DOSE or WAIT_FOR_DROP
#define TEST_DISPENSE_STATE WAIT_FOR_DOSE

static void init_inp_out(void);

int main()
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
           gpio_get_function(PIEZO_PIN),
           gpio_get_dir(PIEZO_PIN),
           gpio_is_pulled_up(PIEZO_PIN),
           gpio_get(PIEZO_PIN));

    // TEST ONLY, write the fake record and start from recovery, remove later
    saved_data_t test_record = {
       .offset = 0,
       .steps_per_rev = TEST_STEPS_PER_REV,
       .main_state = DISPENSE,
       .dispense_state = TEST_DISPENSE_STATE,
       .turning = TEST_TURNING,
       .cur_slot = TEST_CUR_SLOT,
       .pills_dispensed = TEST_CUR_SLOT
    };
    if (storage_write(&test_record, sizeof(test_record), EEPROM_SAVED_START_ADDR))
    {
       shared_data.cur_state = RECOVERY;
    }
    else
    {
       // The state stays BOOT (LED1 blinks) if the EEPROM cannot be written
       printf("TEST: writing the fake record failed\n");
    }

    while (true)
    {
       switch (shared_data.cur_state)
       {
          case BOOT:
             shared_data.cur_state = boot(); // Update the state if btn pressed
             if (shared_data.cur_state == CALIB) clear_event_queue();
             break;
          case CALIB:
             shared_data.cur_state = calib(&shared_data);
             break;
          case WAIT_AFTR_CALIB:
             shared_data.cur_state = wait_aftr_calib();
             if (shared_data.cur_state == DISPENSE && !init_dispense(&shared_data))
             {
                clear_event_queue();
                shared_data.cur_state = BOOT; // If dispense init failed, then go back to boot
             }
             break;
          case DISPENSE:
             shared_data.cur_state = dispense(&shared_data);
             break;
          // Recovery after power loss
          case RECOVERY:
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
}