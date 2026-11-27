#include "calib.h"
#include "states.h"

#include "stdio.h"
#include "hardware/gpio.h"
#include "pico/time.h"

static int steps_until_falling_edge(shared_data_t* shared)
{
    shared->motor_status.direction = 1;

    uint8_t seq_index = shared->motor_status.sequence_index;
    uint32_t direction = shared->motor_status.direction;
    int steps = 0;
    bool clear = gpio_get(OPT_SENSOR_GPIO);
    absolute_time_t next_step = make_timeout_time_ms(2);

    while (true)
    {
        if (time_reached(next_step))
        {
            seq_index = take_step(seq_index, direction);
            next_step = make_timeout_time_ms(NORMAL_SPEED);
            steps++;
        }

        bool blocked = (gpio_get(OPT_SENSOR_GPIO) == 0);
        if (clear && blocked == true)
        {
            shared->motor_status.sequence_index = seq_index;
            return steps;
        }
        clear = !blocked;
    }
}

uint16_t calib_steps(shared_data_t* shared)
{
    steps_until_falling_edge(shared);

    int total = 0;
    for (int i = 0; i < 3; i++)
    {
        const int rev = steps_until_falling_edge(shared);
        printf("%d\n", rev);
        total += rev;
    }

    const int radius = total / 3;
    return (uint16_t)radius;
}

int16_t offset_correction(shared_data_t* shared)
{
    printf("[OFFSET 1] enter: shared=%p\n", (void*)shared);

    uint8_t seq_index = shared->motor_status.sequence_index;
    const int steps_per_rev = (int)(shared->motor_status.steps_per_rev);
    printf("[OFFSET 2] steps_per_rev=%d seq_index=%u\n", steps_per_rev, seq_index);

    if (steps_per_rev <= 0)
    {
        printf("[OFFSET 2b] invalid steps_per_rev, returning INT16_MIN\n");
        return INT16_MIN; // INT16_MIN used to catch empty or invalid calibration.
    }

    const int max_steps = steps_per_rev / 2;
    int side_steps[2] = {0, 0}; // 0 = left (MOTOR_CCW), 1 = right (MOTOR_CW)
    uint64_t last_drop_us = 0;
    absolute_time_t next_step = get_absolute_time();

    for (int side = 0; side < 2; side++)
    {
        const uint32_t dir = (side == 0) ? MOTOR_CCW : MOTOR_CW; // MOTOR_CCW = left, MOTOR_CW = right
        const uint32_t rev_dir = (side == 0) ? MOTOR_CW : MOTOR_CCW; // opposite direction
        int steps = 0;
        bool drop = false;
        int event;

        printf("[OFFSET 3] side=%d dir=%u piezo_init=%d max_steps=%d\n", side, (unsigned)dir, gpio_get(PIEZO_SENSOR_GPIO), max_steps);
        // Check clock and drop first pill
        const uint64_t start_us = time_us_64();

        while (drop == false && steps < max_steps)
        {
            event = gpio_get(PIEZO_SENSOR_GPIO);
            const uint64_t now_us = time_us_64();

            if (event == 0 && (now_us - last_drop_us) > PIEZO_DEBOUNCE_US)
            {
                last_drop_us = now_us;
                drop = true;
                break;
            }

            if (time_reached(next_step))
            {
                seq_index = take_step(seq_index, dir);
                next_step = make_timeout_time_ms(NORMAL_SPEED);
                steps++;
            }
        }
        const uint64_t clock_interval = time_us_64() - start_us;
        printf("[OFFSET 4] side=%d pass1 done: drop=%d steps=%d interval_us=%llu\n",
               side, drop, steps, (unsigned long long)clock_interval);

        if (!drop)
        {
            shared->motor_status.sequence_index = seq_index;
            shared->motor_status.direction = dir;
            return INT16_MIN;
        }

        // Check clock again and estimate actual drop step
        double divider = (clock_interval > 0) ? ((double)(PILL_DROP_TIME_MS * 1000ULL) / (double)clock_interval) : 0.0;
        if (divider > 1.0) divider = 1.0;
        const int estimated_steps = steps - (int)(steps * divider);

        // Correct to full rotation
        const int remaining = (steps_per_rev - (steps % steps_per_rev)) % steps_per_rev;
        printf("[OFFSET 5] side=%d est=%d remaining=%d\n", side, estimated_steps, remaining);
        for (int i = 0; i < remaining;)
        {
            if (time_reached(next_step))
            {
                seq_index = take_step(seq_index, dir);
                next_step = make_timeout_time_ms(NORMAL_SPEED);
                i++;
            }
        }

        // Reset step counter and run fast until (estimated_steps - buffer)
        steps = 0;
        const int fast_target = estimated_steps - STEP_BUFFER;
        printf("[OFFSET 6] side=%d full rev done, fast_target=%d\n", side, fast_target);

        while (steps < fast_target)
        {
            if (time_reached(next_step))
            {
                seq_index = take_step(seq_index, dir);
                next_step = make_timeout_time_ms(NORMAL_SPEED);
                steps++;
            }
        }

        // Run slowly until second pill drops
        printf("[OFFSET 7] side=%d starting slow pass\n", side);
        drop = false;
        while (drop == false && steps < max_steps)
        {
            event = gpio_get(PIEZO_SENSOR_GPIO);
            const uint64_t now_us = time_us_64();

            if (event == 0 && (now_us - last_drop_us) > PIEZO_DEBOUNCE_US)
            {
                last_drop_us = now_us;
                drop = true;
                break;
            }

            if (time_reached(next_step))
            {
                seq_index = take_step(seq_index, dir);
                next_step = make_timeout_time_ms(SLOW_SPEED);
                steps++;
            }
        }
        printf("[OFFSET 8] side=%d pass2 done: drop=%d steps=%d\n", side, drop, steps);

        if (!drop)
        {
            shared->motor_status.sequence_index = seq_index;
            shared->motor_status.direction = dir;
            return INT16_MIN;
        }

        // Save accurate step count for this side
        side_steps[side] = steps;

        // Return back to original spot
        printf("[OFFSET 9] side=%d returning %d steps\n", side, steps);
        for (int i = 0; i < steps;)
        {
            if (time_reached(next_step))
            {
                seq_index = take_step(seq_index, rev_dir);
                next_step = make_timeout_time_ms(NORMAL_SPEED);
                i++;
            }
        }
    }

    // Calculate center offset (left - right) / 2
    const int correction = (side_steps[0] - side_steps[1]) / 2;
    printf("[OFFSET 10] left=%d right=%d correction=%d\n", side_steps[0], side_steps[1], correction);

    // Run motor to the middle
    const uint32_t move_dir = (correction > 0) ? MOTOR_CCW : MOTOR_CW;
    const int move_count = (correction > 0) ? correction : -correction;

    for (int i = 0; i < move_count;)
    {
        if (time_reached(next_step))
        {
            seq_index = take_step(seq_index, move_dir);
            next_step = make_timeout_time_ms(NORMAL_SPEED);
            i++;
        }
    }

    shared->motor_status.sequence_index = seq_index;
    shared->motor_status.direction = move_dir;

    printf("[OFFSET 11] done\n");
    return (int16_t)correction;
}
