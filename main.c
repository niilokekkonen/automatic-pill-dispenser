#include "leds.h"
#include "stdio.h"

int main ()
{
    printf("Hello World");
    init_leds(LED_MASK);
    while (true)
    {
        blink_led(LED1_PIN);
    }
}