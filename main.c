#include <pico/stdio.h>

#include "leds.h"
#include "states.h"
#include "stdio.h"

int main ()
{
		shared_data_t shared_data = {.cur_state = BOOT};
		stdio_init_all();
    init_leds(LED_MASK);
		while (true)
		{
			switch (shared_data.cur_state)
			{
				case BOOT:
					// TODO: Boot state
					break;
				case CALIB:
					// TODO: Calib state
					break;
				case DISPENSE:
					// TODO: Dispense state, break into smaller states
					break;
			}
		}
}