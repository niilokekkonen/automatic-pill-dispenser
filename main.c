#include "leds.h"
#include "stdio.h"
#include "pico/stdio.h"

int main ()
{
    stdio_init_all();
    printf("Hello World");
    init_leds(LED_MASK);
}
