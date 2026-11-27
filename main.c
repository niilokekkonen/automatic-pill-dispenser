#include "leds.h"
#include "stdio.h"

int main ()
{
    printf("Hello World");
    init_leds(LED_MASK);
	//blink_led(LED1_PIN);
		blink_n_times(LED1_PIN, BLINK_OUT_OF_PILLS);

}