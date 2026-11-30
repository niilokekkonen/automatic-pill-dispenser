#include <pico/stdio.h>
#include "buttons.h"
#include "events.h"
#include "input.h"
#include "leds.h"
#include "states.h"
#include "stdio.h"
#include "motor.h"
#include "init.h"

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
				if (shared_data.cur_state == CALIB) clear_event_queue();
				break;
			case CALIB:
				printf("Moved to calib\n");
				clear_event_queue();
				// TODO: FIX CALIB -> shared_data.cur_state = calib(&shared_data);
				shared_data.motor_status.steps_per_rev = 4096; // <- for test
				shared_data.cur_state = WAIT_AFTR_CALIB;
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
	init_input();
}
