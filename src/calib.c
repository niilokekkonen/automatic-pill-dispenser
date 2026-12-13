// Created by Jasper

#include "calib.h"

#include "events.h"
#include "input.h"
#include "piezo.h"
#include "states.h"

#include "stdio.h"
#include "hardware/gpio.h"
#include "pico/time.h"
#include "pico/util/queue.h"


// Runs until it detects a falling edge from the light sensor
int steps_until_falling_edge(uint8_t* seq_index)
{
    uint8_t idx = *seq_index;
    int steps = 0;
    bool clear = gpio_get(OPT_SENSOR_GPIO);
    absolute_time_t next_step = make_timeout_time_ms(2);

    while (true)
    {
        if (time_reached(next_step))
        {
            idx = take_step(idx, MOTOR_CW);
            next_step = make_timeout_time_ms(NORMAL_SPEED);
            steps++;
        }

        bool blocked = (gpio_get(OPT_SENSOR_GPIO) == 0);
        if (clear && blocked == true)
        {
            *seq_index = idx;
            return steps;
        }
        clear = !blocked;
    }
}

// Runs until it detects a rising edge from the light sensor
int steps_until_rising_edge(uint8_t* seq_index)
{
    uint8_t idx = *seq_index;
    int steps = 0;
    bool blocked = (gpio_get(OPT_SENSOR_GPIO) == 0);
    absolute_time_t next_step = make_timeout_time_ms(2);

    while (true)
    {
        if (time_reached(next_step))
        {
            idx = take_step(idx, MOTOR_CCW);
            next_step = make_timeout_time_ms(NORMAL_SPEED);
            steps++;
        }

        bool clear = (gpio_get(OPT_SENSOR_GPIO) != 0);
        if (blocked && clear == true)
        {
            *seq_index = idx;
            return steps;
        }
        blocked = !clear;
    }
}

// Calibrates the steps per revolution
uint16_t calib_steps(shared_data_t* shared)
{
    shared->motor_status.direction = MOTOR_CW;
    steps_until_falling_edge(&shared->motor_status.sequence_index);

    int total = 0;
    for (int i = 0; i < 3; i++)
    {
        const int rev = steps_until_falling_edge(&shared->motor_status.sequence_index);
        printf("%d\n", rev);
        total += rev;
    }

    const int radius = total / 3;
    return (uint16_t)radius;
}

// Checks if the Piezo sensor has registered a drop into the queue
static bool check_piezo_drop(offset_context_t* ctx)
{
    event_t event = EVENT_NONE;
    if (!remove_event(&event))
    {
        return false;
    }

    const uint64_t now_us = time_us_64();
    if (event == EVENT_PIEZO && (now_us - ctx->last_drop_us) > PIEZO_DEBOUNCE_US)
    {
        ctx->last_drop_us = now_us;
        return true;
    }

    return false;
}


// Runs count amount of steps to the given direction
static void step_fixed(offset_context_t* ctx, uint32_t dir, int count, uint32_t speed_ms)
{
    for (int i = 0; i < count;)
    {
        if (time_reached(ctx->next_step))
        {
            ctx->seq_index = take_step(ctx->seq_index, dir);
            ctx->next_step = make_timeout_time_ms(speed_ms);
            i++;
        }
    }
}

// Runs until a pill drop is measured in a known limit of steps
static bool step_until_drop(offset_context_t* ctx, uint32_t dir, int* steps, int limit, uint32_t speed_ms)
{
    while (*steps < limit)
    {
        if (check_piezo_drop(ctx))
        {
            return true;
        }
        if (time_reached(ctx->next_step))
        {
            ctx->seq_index = take_step(ctx->seq_index, dir);
            ctx->next_step = make_timeout_time_ms(speed_ms);
            (*steps)++;
        }
    }
    return false;
}

// Idles for a given duration and flushes the queue
static void idle_and_drain(uint32_t duration_ms)
{
    event_t event = EVENT_NONE;
    const absolute_time_t idle_until = make_timeout_time_ms(duration_ms);
    while (!time_reached(idle_until))
    {
        remove_event(&event);
    }
    clear_event_queue();
}


// Estimates the step at which the pill began to drop using Newtons laws
static int estimate_drop_steps(int steps, uint64_t clock_interval)
{
    if (clock_interval == 0 || steps <= 0)
    {
        return steps;
    }
    const uint64_t fall_us = (uint64_t)PILL_DROP_TIME_MS * 1000ULL;

    if (fall_us >= clock_interval)
    {
        return 0;
    }

    return steps - (int)(((uint64_t)steps * fall_us) / clock_interval);
}

// Returns back to the falling edge from either side
static void return_to_edge(offset_context_t* ctx, int side)
{
    if (side == 0)
    {
        steps_until_falling_edge(&ctx->seq_index);
    }
    else
    {
        steps_until_rising_edge(&ctx->seq_index);
        ctx->next_step = make_timeout_time_ms(FAST_SPEED);
        step_fixed(ctx, MOTOR_CCW, EDGE_CLEAR_STEPS, FAST_SPEED);
        steps_until_falling_edge(&ctx->seq_index);
    }
    ctx->next_step = make_timeout_time_ms(NORMAL_SPEED);
}

// Preloads CCW backlash onto the rising edge
static void preload_ccw_edge(offset_context_t* ctx)
{
    ctx->next_step = make_timeout_time_ms(FAST_SPEED);
    step_fixed(ctx, MOTOR_CW, EDGE_CLEAR_STEPS, FAST_SPEED);
    steps_until_rising_edge(&ctx->seq_index);
    ctx->next_step = make_timeout_time_ms(NORMAL_SPEED);
}


// Runs a two drop routine for the given side (0 = counterclockwise, 1 = clockwise)
static int measure_side(offset_context_t* ctx, int side, int max_steps)
{
    const uint32_t dir = (side == 0) ? MOTOR_CCW : MOTOR_CW;

    printf("[OFFSET 3] side=%d dir=%u piezo_init=%d max_steps=%d\n", side, (unsigned)dir, gpio_get(PIEZO_PIN),
           max_steps);

    if (side == 0)
    {
        preload_ccw_edge(ctx);
    }

    // Drop 1: find rough drop point at normal speed
    clear_event_queue();
    int steps = 0;
    const uint64_t start_us = time_us_64();
    bool drop = step_until_drop(ctx, dir, &steps, max_steps, FAST_SPEED);
    const uint64_t clock_interval = time_us_64() - start_us;
    printf("[OFFSET 4] side=%d pass1 done: drop=%d steps=%d interval_us=%llu\n", side, drop, steps,
           (unsigned long long)clock_interval);
    if (!drop)
    {
        return -1;
    }

    // Estimate actual drop step, return to start and wait for 0,5s
    const int estimated_steps = estimate_drop_steps(steps, clock_interval);
    printf("[OFFSET 5] side=%d est=%d remaining=%d\n", side, estimated_steps, steps);
    return_to_edge(ctx, side);
    if (side == 0)
    {
        preload_ccw_edge(ctx);
    }
    idle_and_drain(500);

    // Drop 2: approach quickly and then drop the pill slowly for an accurate result
    steps = 0;
    int slot = ctx->steps_per_rev / 8;
    const int fast_target = slot + (estimated_steps - STEP_BUFFER);
    printf("[OFFSET 6] side=%d full rev done, fast_target=%d\n", side, fast_target);
    drop = step_until_drop(ctx, dir, &steps, fast_target, NORMAL_SPEED);

    printf("[OFFSET 7] side=%d starting slow pass\n", side);
    if (!drop)
    {
        drop = step_until_drop(ctx, dir, &steps, max_steps, SLOW_SPEED);
    }

    printf("[OFFSET 8] side=%d pass2 done: drop=%d steps=%d\n", side, drop, steps);
    if (!drop)
    {
        return -1;
    }

    // Return back to original spot
    printf("[OFFSET 9] side=%d returning to optical edge\n", side);
    return_to_edge(ctx, side);

    return steps;
}


// Runs a two drop routine for both sides and calculated the close approximate center by subtracting the needed steps
// per side to drop the pill from each other
int16_t offset_correction(shared_data_t* shared)
{
    clear_event_queue();
    printf("[OFFSET 1] enter: shared=%p\n", (void*)shared);

    const int steps_per_rev = (int)(shared->motor_status.steps_per_rev);
    offset_context_t ctx = {

        .seq_index = shared->motor_status.sequence_index,
        .next_step = get_absolute_time(),
        .last_drop_us = 0,
        .steps_per_rev = shared->motor_status.steps_per_rev

    };

    printf("[OFFSET 2] steps_per_rev=%d seq_index=%u\n", steps_per_rev, ctx.seq_index);
    if (steps_per_rev <= 0)
    {
        printf("[OFFSET 2b] invalid steps_per_rev, returning INT16_MIN\n");
        return INT16_MIN;
    }

    const int max_steps = steps_per_rev / 2;
    int side_steps[2] = {0, 0}; // 0 = left (MOTOR_CCW), 1 = right (MOTOR_CW)

    for (int side = 0; side < 2; side++)
    {
        side_steps[side] = measure_side(&ctx, side, max_steps);
        if (side_steps[side] < 0)
        {
            shared->motor_status.sequence_index = ctx.seq_index;
            shared->motor_status.direction = (side == 0) ? MOTOR_CCW : MOTOR_CW;
            return INT16_MIN;
        }
    }

    // Calculate center offset and move motor to the middle
    const int correction = (side_steps[0] - side_steps[1]) / 2;
    const uint32_t move_dir = (correction > 0) ? MOTOR_CCW : MOTOR_CW;
    int move_count = (correction > 0) ? correction : -correction;
    move_count = (move_count > CENTER_OVERSHOOT) ? (move_count - CENTER_OVERSHOOT) : 0;
    const int trimmed_correction = (correction > 0) ? move_count : -move_count;

    printf("[OFFSET 10] left=%d right=%d correction=%d trimmed=%d\n", side_steps[0], side_steps[1], correction,
           trimmed_correction);

    if (trimmed_correction > 0)
    {
        preload_ccw_edge(&ctx);
    }
    step_fixed(&ctx, move_dir, move_count, NORMAL_SPEED);

    shared->motor_status.sequence_index = ctx.seq_index;
    shared->motor_status.direction = move_dir;

    printf("[OFFSET 11] done\n");
    return (int16_t)trimmed_correction;
}
