#include "calib.h"

#include "hardware/gpio.h"
#include "pico/time.h"

static int steps_until_falling_edge() {
    int steps = 0;
    bool clear = gpio_get(FORK);

    while (true) {
        step_motor(step_index, coil_pins);
        sleep_ms(2);
        steps++;

        bool blocked = (gpio_get(FORK) == 0);
        if (clear && blocked == true) {
            return steps;
        }
        clear = !blocked;
    }
}

uint16_t calib_steps()
{
    steps_until_falling_edge();

    int total = 0;
    for (int i = 0; i < 3; i++)
    {
        int rev = steps_until_falling_edge();
        total += rev;
    }

    int radius = total / 3;
    printf("Average steps per revolution: %d\n", radius);
    return (uint16_t)radius;
}

uint16_t offset_correction()
{
    int side_steps[2] = {0, 0}; // 0 = left, 1 = right
    uint64_t last_drop_us = 0;

    for (int side = 0; side < 2; side++)
    {
        int dir = (side == 0) ? -1 : 1; // -1 = left, 1 = right
        int steps = 0;
        bool drop = false;
        int event;

        // Check clock and drop first pill
        uint64_t start_us = time_us_64();

        while (drop == false)
        {
            event = gpio_get(piezo);
            uint64_t now_us = time_us_64();

            if (event == 0 && (now_us - last_drop_us) > PIEZO_DEBOUNCE_US)
            {
                last_drop_us = now_us;
                drop = true;
                break;
            }

            run_step(dir, NORMAL_SPEED);
            steps++;
        }

        // Check clock again and estimate actual drop step
        uint64_t clock_interval = time_us_64() - start_us;
        double divider = (double)DROP_TIME_US / (double)clock_interval;
        int estimated_steps = steps - (int)(steps * divider);

        // Correct to full rotation
        int remaining = STEPS_PER_REV - (steps % STEPS_PER_REV);
        for (int i = 0; i < remaining; i++)
        {
            run_step(dir, NORMAL_SPEED);
        }

        // Reset step counter and run fast until (estimated_steps - buffer)
        steps = 0;
        int fast_target = estimated_steps - STEP_BUFFER;

        while (steps < fast_target)
        {
            run_step(dir, NORMAL_SPEED);
            steps++;
        }

        // Run slowly until second pill drops
        drop = false;
        while (drop == false)
        {
            event = gpio_get(piezo);
            uint64_t now_us = time_us_64();

            if (event == 0 && (now_us - last_drop_us) > PIEZO_DEBOUNCE_US)
            {
                last_drop_us = now_us;
                drop = true;
                break;
            }

            run_step(dir, SLOW_SPEED);
            steps++;
        }

        // Save accurate step count for this side
        side_steps[side] = steps;

        // Return back to original spot
        for (int i = 0; i < steps; i++)
        {
            run_step(-dir, NORMAL_SPEED);
        }
    }

    // Calculate center offset (left - right) / 2
    int correction = (side_steps[0] - side_steps[1]) / 2;

    // Run motor to the middle
    int move_dir = (correction > 0) ? -1 : 1;
    int move_count = (correction > 0) ? correction : -correction;

    for (int i = 0; i < move_count; i++)
    {
        run_step(move_dir, NORMAL_SPEED);
    }


    return (uint16_t)correction; // Return correction value for later use
}