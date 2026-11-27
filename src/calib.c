#include "calib.h"
#include "states.h"

#include "hardware/gpio.h"
#include "pico/time.h"

static int steps_until_falling_edge()
{
    int steps = 0;
    bool clear = gpio_get(FORK);

    while (true)
    {
        run_step(dir);
        sleep_ms(2);
        steps++;

        bool blocked = (gpio_get(FORK) == 0);
        if (clear && blocked == true)
        {
            return steps;
        }
        clear = !blocked;
    }
}

static uint16_t calib_steps()
{
    steps_until_falling_edge();

    int total = 0;
    for (int i = 0; i < 3; i++)
    {
        const int rev = steps_until_falling_edge();
        total += rev;
    }

    const int radius = total / 3;
    return (uint16_t)radius;
}

static int16_t offset_correction(shared_data_t* shared)
{
    const motor_state_t motor_status = shared->motor_status;
    const int steps_per_rev = (int)(motor_status.steps_per_rev);
    if (steps_per_rev <= 0)
    {
        return INT16_MIN; // INT16_MIN used to catch empty or invalid calibration.
    }

    int max_steps = steps_per_rev / 2;
    int side_steps[2] = {0, 0}; // 0 = left, 1 = right
    uint64_t last_drop_us = 0;

    for (int side = 0; side < 2; side++)
    {
        int dir = (side == 0) ? -1 : 1; // -1 = left, 1 = right
        int steps = 0;
        bool drop = false;
        int event;

        // Check clock and drop first pill
        const uint64_t start_us = time_us_64();

        while (drop == false && steps < max_steps)
        {
            event = gpio_get(piezo);
            const uint64_t now_us = time_us_64();

            if (event == 0 && (now_us - last_drop_us) > PIEZO_DEBOUNCE_US)
            {
                last_drop_us = now_us;
                drop = true;
                break;
            }

            run_step(dir, NORMAL_SPEED);
            steps++;
        }

        if (!drop)
        {
            return INT16_MIN; // INT16_MIN used to catch empty or invalid calibration.
        }

        // Check clock again and estimate actual drop step
        const uint64_t clock_interval = time_us_64() - start_us;
        double divider = (clock_interval > 0) ? ((double)DROP_TIME_US / (double)clock_interval) : 0.0;
        if (divider > 1.0) divider = 1.0;
        int estimated_steps = steps - (int)(steps * divider);

        // Correct to full rotation
        const int remaining = (steps_per_rev - (steps % steps_per_rev)) % steps_per_rev;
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
        while (drop == false && steps < max_steps)
        {
            event = gpio_get(piezo);
            const uint64_t now_us = time_us_64();

            if (event == 0 && (now_us - last_drop_us) > PIEZO_DEBOUNCE_US)
            {
                last_drop_us = now_us;
                drop = true;
                break;
            }

            run_step(dir, SLOW_SPEED);
            steps++;
        }

        if (!drop)
        {
            return INT16_MIN; // INT16_MIN used to catch empty or invalid calibration.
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
    const int correction = (side_steps[0] - side_steps[1]) / 2;

    // Run motor to the middle
    int move_dir = (correction > 0) ? -1 : 1;
    const int move_count = (correction > 0) ? correction : -correction;

    for (int i = 0; i < move_count; i++)
    {
        run_step(move_dir, NORMAL_SPEED);
    }

    return (int16_t)correction; // Return correction value for later use
}
