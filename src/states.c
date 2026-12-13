//
// Created by niilo on 11/27/2026.
//
#include "states.h"

#include <string.h>

#include "calib.h"
#include "commands.h"
#include "events.h"
#include "leds.h"
#include "log.h"
#include "pico/time.h"
#include "stdio.h"
#include "saved_data.h"
#include "storage.h"
#include "recovery.h"
#include "eeprom.h"
#include "lora.h"

// Substate machine for dispense logic
typedef struct
{
    dispense_state_t sub_state;
    absolute_time_t drop_timeout; // deadline for pill drop
    uint8_t pills_dispensed;
} dispense_data_t;


// Substate machine functions
static dispense_state_t wait_for_dose(shared_data_t* shared, saved_data_t* dev_conf);
static dispense_state_t turning(shared_data_t* shared, dispense_data_t* dispense_d, saved_data_t* dev_conf);
static dispense_state_t wait_for_drop(shared_data_t* shared, dispense_data_t* dispense_d, saved_data_t* dev_conf);
static dispense_state_t blink(shared_data_t* shared);
static dispense_state_t check_slot(shared_data_t* shared);

static bool save_device_data(const saved_data_t* dev_conf);

static void empty_config(saved_data_t* dev_conf);
static void update_config(const shared_data_t* shared, saved_data_t* dev_conf,
                          const dispense_data_t* disp_d, uint8_t turning);
static void restore_config(shared_data_t* shared, const saved_data_t* dev_conf,
                           dispense_data_t* disp_d);
static state_t load_at_boot(shared_data_t* shared, saved_data_t* dev_conf);
static void report(const char* label, const char* detail);


static dispense_data_t dispense_data; // Dispense state data

static saved_data_t saved_data; // Data which is saved to EEPROM


const char* state_to_str(state_t state)
{
    switch (state)
    {
    case BOOT: return "BOOT";
    case CALIB: return "CALIB";
    case WAIT_AFTR_CALIB: return "WAIT_AFTR_CALIB";
    case DISPENSE: return "DISPENSE";
    case RECOVERY: return "RECOVERY";
    default: return "UNKNOWN";
    }
}

// Tries loading device data from EEPROM,
// IF it fails return calib, else continue program where left off
static state_t load_at_boot(shared_data_t* shared, saved_data_t* dev_conf)
{
    if (!load_device_data(dev_conf))
    {
        // If no state is found on EEPROM, set safe initial values
        empty_config(dev_conf);
        return BOOT;
    }
    if (dev_conf->main_state != DISPENSE) return BOOT;
    if (dev_conf->main_state == DISPENSE && !dev_conf->turning)
    {
        restore_config(shared, dev_conf, &dispense_data);
        shared->nxt_dispense_stamp = delayed_by_ms(get_absolute_time(), DOSE_INTERVAL_MS);
        return RECOVERY;
    }
    if (dev_conf->main_state == DISPENSE && dev_conf->turning)
    {
        restore_config(shared, dev_conf, &dispense_data);
        shared->nxt_dispense_stamp = delayed_by_ms(get_absolute_time(), DOSE_INTERVAL_MS);
        return RECOVERY;
    }
    return BOOT;
}

// Boot state
// Returns calib/boot if EEPROM has no data
// If EEPROM has data returns state to go back to
state_t boot(shared_data_t* shared)
{
    static uint8_t boot_checked = 0; // 1 = checked, 0 = !checked
    if (!boot_checked)
    {
        boot_checked = 1;
        report(BOOT_LABEL, STATE_BOOT);
        state_t next_state = load_at_boot(shared, &saved_data);
        if (next_state != BOOT)
        {
            set_led(LED1_PIN, LED_OFF);
            set_led(LED3_PIN, LED_OFF);
            if (next_state == RECOVERY)
                report(RECOVERY_LABEL,
                       STATE_RECOVERY);
            else report(CHANGE_LABEL, STATE_DISPENSE);
            return next_state;
        }
    }
    blink_led(LED1_PIN);
    event_t event = EVENT_NONE;
    if (remove_event(&event))
    {
        if (event == EVENT_SW0)
        {
            set_led(LED1_PIN, LED_OFF);
            set_led(LED3_PIN, LED_OFF);
            report(CHANGE_LABEL, STATE_CALIB);
            return CALIB;
        }
    }
    return BOOT;
}

// Waits for btn after calib
state_t wait_aftr_calib(void)
{
    set_led(LED2_PIN, LED_ON);
    event_t event = EVENT_NONE;
    if (remove_event(&event))
    {
        if (event == EVENT_SW1)
        {
            set_led(LED2_PIN, LED_OFF);
            report(CHANGE_LABEL, STATE_DISPENSE);
            return DISPENSE;
        }
    }
    return WAIT_AFTR_CALIB;
}

state_t calib(shared_data_t* shared)
{
    clear_event_queue();
    printf("[CALIB 1] starting calib_steps\n");

    shared->motor_status.steps_per_rev = calib_steps(shared);

    printf("[CALIB 2] calib_steps done: steps_per_rev=%u\n", shared->motor_status.steps_per_rev);
    printf("[CALIB 3] calling blink_led\n");
    printf("[CALIB 4] waiting for EVENT_SW0\n");
    event_t event = EVENT_NONE;
    clear_event_queue();
    bool pressed = false;
    while (pressed == false)
    {
        blink_led(LED1_PIN);
        read_console_commands();
        if (remove_event(&event) && event == EVENT_SW0)
        {
            printf("[CALIB 5] EVENT_SW0 received\n");
            set_led(LED1_PIN, LED_OFF);
            pressed = true;
        }
    }
    printf("[CALIB 6] calling offset_correction\n");
    const int16_t offset = offset_correction(shared);
    printf("[CALIB 7] offset_correction returned: %d\n", offset);

    if (offset == INT16_MIN)
    {
        printf("[CALIB 8] ERROR: offset_correction failed (INT16_MIN)\n");
        clear_event_queue();
        return BOOT;
    }
    else
    {
        shared->motor_status.offset = offset;
    }
    printf("[CALIB 9] returning DISPENSE\n");

    update_config(shared, &saved_data, &dispense_data, 0); // Init saved config
    int16_t pasi = saved_data.offset;
    printf("[CALIB 10] pasi returned: %d\n", pasi);
    if (save_device_data(&saved_data))
    {
        return WAIT_AFTR_CALIB;
    }
    else
    {
        clear_event_queue();
        return BOOT;
    }
}

// Recovery after power loss during dispense
// Centers the wheel on the opto fork, moves it
// to correct slot and resumes dispensing:

// Assumptions recovery() makes about dispense:
// EEPROM record:
// - It is saved BEFORE start_motor() of every turn, with turning = 1 and the OLD cur_slot
// - It is saved when the turn ends (cur_slot already increased), with turning = 0 and
//   dispense_state = WAIT_FOR_DROP
// - It is saved when the pill drop has been handled, with dispense_state = WAIT_FOR_DOSE
//   and the updated pills_dispensed
// - correct Slot is N * steps_per_rev / SLOT_COUNT steps CW from the calibration slot (fork center)
//   and slot 8 is the same place as slot 0
state_t recovery(shared_data_t* shared)
{
    // Copy of the record that is read from EEPROM
    saved_data_t saved;
    // Drop old button and piezo events
    clear_event_queue();
    printf("[RECOVERY 1] reading saved data\n");
    // Read the record, the CRC is checked inside storage_read
    if (!storage_read(&saved, sizeof(saved), DEVICE_STATE_START_ADDR))
    {
        printf("[RECOVERY] EEPROM read failed, going to boot\n");
        return BOOT;
    }
    // One slot further if the power was lost in the middle of a turn
    uint8_t target_slot = saved.cur_slot + saved.turning;
    // Restore the values that init_dispense() normally sets up
    shared->motor_status.steps_per_rev = saved.steps_per_rev;
    shared->motor_status.offset = saved.offset;
    printf("[RECOVERY 2] starting recovery_calib\n");
    // Find the fork and move to its center, this is the calibration slot
    recovery_calib(shared);
    // Slot 8 is the same place as the center, so the modulo gives 0 steps for it
    uint32_t steps_to_slot = (uint32_t)(target_slot % SLOT_COUNT) * saved.steps_per_rev / SLOT_COUNT;
    printf("[RECOVERY 3] moving %u steps to slot %u\n", steps_to_slot, target_slot);
    // Drop events from the sweep, a pill dropping during the move will still be seen
    clear_event_queue();
    // No move needed when the target is the calibration slot, start_motor refuses 0 steps
    if (steps_to_slot > 0)
    {
        start_motor(&shared->motor_status, steps_to_slot, MOTOR_CW, NORMAL_SPEED);
        // Wait until the wheel has reached the slot
        while (is_motor_running(&shared->motor_status))
        {
            update_motor(&shared->motor_status);
        }
    }
    // Wheel is now at the target slot
    shared->cur_slot = target_slot;
    dispense_data.pills_dispensed = saved.pills_dispensed;
    bool wait_for_pill = saved.turning || saved.dispense_state == WAIT_FOR_DROP;
    if (wait_for_pill)
    {
        // Queued piezo events are counted by wait_for_drop, no pill in time = blink
        dispense_data.sub_state = WAIT_FOR_DROP;
        dispense_data.drop_timeout = delayed_by_ms(get_absolute_time(), PILL_DROP_TIME_MS);
        // check_slot() adds one dose interval (30 s) to this after the drop
        shared->nxt_dispense_stamp = get_absolute_time();
    }
    else
    {
        // Wheel was resting, wait one full interval (30 s) before the next dose
        dispense_data.sub_state = WAIT_FOR_DOSE;
        shared->nxt_dispense_stamp = delayed_by_ms(get_absolute_time(), DOSE_INTERVAL_MS);
    }
    printf("[RECOVERY 4] done, resuming dispense\n");
    return DISPENSE;
}

// Inits the dispense settings before dispensing
// Returns true if init was successful, and saved data to EEPROM
// Returns false if not calibrated, or saving data failed
bool init_dispense(shared_data_t* shared)
{
    if (shared->motor_status.steps_per_rev == 0) return false;
    dispense_data.drop_timeout = nil_time; // Reset drop timeout
    dispense_data.pills_dispensed = 0;
    dispense_data.sub_state = WAIT_FOR_DOSE;
    shared->cur_slot = 0;
    shared->nxt_dispense_stamp = get_absolute_time();
    update_config(shared, &saved_data, &dispense_data, 0); // Init saved config
    if (save_device_data(&saved_data)) return true;
    return false;
}

// Substate machine that handles dispense logic
// Returns the BOOT if all were dispensed, else DISPENSE
state_t dispense(shared_data_t* shared)
{
    switch (dispense_data.sub_state)
    {
    case WAIT_FOR_DOSE:
        dispense_data.sub_state = wait_for_dose(shared, &saved_data);
        break;
    case TURNING:
        dispense_data.sub_state = turning(shared, &dispense_data, &saved_data);
        break;
    case WAIT_FOR_DROP:
        dispense_data.sub_state = wait_for_drop(shared, &dispense_data, &saved_data);
        break;
    case BLINK:
        dispense_data.sub_state = blink(shared);
        break;
    case DISPENSE_DONE:
        break; // Empty state to handle it later
    }
    if (dispense_data.sub_state == DISPENSE_DONE)
    {
        set_led(LED3_PIN, LED_ON);
        clear_event_queue();
        update_config(shared, &saved_data, &dispense_data, 0);
        saved_data.main_state = BOOT;
        if (!save_device_data(&saved_data)) printf("Failed to save device config\n");
        report(CHANGE_LABEL, EVENT_DISPENSER_EMPTY);
        return BOOT;
    }
    return DISPENSE;
}

// Substate function definitions
static dispense_state_t wait_for_dose(shared_data_t* shared, saved_data_t* dev_conf)
{
    set_led(LED1_PIN, LED_OFF);
    // Wait for nxt dispense time to be reached
    if (!time_reached(shared->nxt_dispense_stamp)) return WAIT_FOR_DOSE;
    // Calculate steps to prevent losing them overtime
    uint32_t steps_to_turn = (shared->cur_slot + 1) * shared->motor_status.steps_per_rev / SLOT_COUNT
        - (shared->cur_slot * shared->motor_status.steps_per_rev) / SLOT_COUNT;
    clear_event_queue();
    bool started_motor = start_motor(&shared->motor_status, steps_to_turn,
                                     MOTOR_CW, NORMAL_SPEED);
    if (started_motor)
    {
        dispense_data.sub_state = TURNING;
        update_config(shared, dev_conf, &dispense_data, 1); // Starting to turn, save that
        if (!save_device_data(dev_conf)) printf("Failed to save device config\n");
        return TURNING;
    }
    return WAIT_FOR_DOSE;
}

// updates motor step, and delays next drop timeout
// Goes to wait for drop state, after motor has stopped turning
static dispense_state_t turning(shared_data_t* shared, dispense_data_t* dispense_d, saved_data_t* dev_conf)
{
    update_motor(&shared->motor_status);
    if (is_motor_running(&shared->motor_status)) return TURNING;
    shared->cur_slot++;
    dispense_d->sub_state = WAIT_FOR_DROP;
    update_config(shared, dev_conf, dispense_d, 0); // stopping turn
    if (!save_device_data(dev_conf)) printf("Failed to save device config\n");
    // start the drop timeout to wait for pill drop
    dispense_d->drop_timeout = delayed_by_ms(get_absolute_time(), PILL_DROP_TIME_MS);
    return WAIT_FOR_DROP;
}

// Looks for time interval, if piezo is detected before pill dropped, else empty
static dispense_state_t wait_for_drop(shared_data_t* shared, dispense_data_t* dispense_d, saved_data_t* dev_conf)
{
    event_t event = EVENT_NONE;
    if (remove_event(&event))
    {
        if (event == EVENT_PIEZO)
        {
            dispense_d->pills_dispensed++;
            dispense_state_t next = check_slot(shared);
            dispense_d->sub_state = next;
            update_config(shared, dev_conf, dispense_d, 0);
            if (!save_device_data(dev_conf)) printf("Failed to save device config\n");
            shared->motor_status.nxt_step_time = delayed_by_ms(get_absolute_time(), NORMAL_SPEED);
            report(CHANGE_LABEL, EVENT_PILL_DISPENSED);
            return next; // Successfully dosed pills, go back to wait for next dose
        }
        return WAIT_FOR_DROP;
    }
    if (time_reached(dispense_d->drop_timeout))
    {
        set_led(LED2_PIN, LED_OFF);
        dispense_d->sub_state = BLINK;
        update_config(shared, dev_conf, dispense_d, 0);
        if (!save_device_data(dev_conf)) printf("Failed to save device config\n");
        shared->motor_status.nxt_step_time = delayed_by_ms(get_absolute_time(), NORMAL_SPEED);
        report(CHANGE_LABEL, EVENT_PILL_NOT_DISPENSED);
        return BLINK;
    }
    return WAIT_FOR_DROP;
}

// Checks if current slot is 7, if not delays next dose
// Returns dispense done state if all slots have been 'dropped'
// else returns wait for dose
static dispense_state_t check_slot(shared_data_t* shared)
{
    // Check if that pill was the last one
    if (shared->cur_slot >= TURN_COUNT) return DISPENSE_DONE;
    // If not, then move time, and wait for next dose
    shared->nxt_dispense_stamp = delayed_by_ms(shared->nxt_dispense_stamp, DOSE_INTERVAL_MS);
    return WAIT_FOR_DOSE;
}

// Blink state when pill is not recognized to have been dropped
// Returns blink until all blinks have been blinked
// Then continues to wait for dose or dispense done
static dispense_state_t blink(shared_data_t* shared)
{
    if (blink_n_times(LED2_PIN, BLINK_OUT_OF_PILLS))
        return check_slot(shared);
    return BLINK;
}

// saves device data to EEPROM
// Returns true if successful
// Else false
static bool save_device_data(const saved_data_t* dev_conf)
{
    return storage_write(dev_conf, sizeof(saved_data_t), DEVICE_STATE_START_ADDR);
}

// loads device data from EEPROM
// Returns true if successful
// Else false
bool load_device_data(saved_data_t* dev_conf)
{
    return storage_read(dev_conf, sizeof(saved_data_t), DEVICE_STATE_START_ADDR);
}

// set empty device config, at beginning
static void empty_config(saved_data_t* dev_conf)
{
    if (dev_conf == NULL) return;
    dev_conf->offset = 0;
    dev_conf->steps_per_rev = 0;
    dev_conf->main_state = BOOT;
    dev_conf->dispense_state = 0;
    dev_conf->turning = 0;
    dev_conf->cur_slot = 0;
    dev_conf->pills_dispensed = 0;
    dev_conf->reserved = 0;
}

// updates saved data with proper values when starting dispense mode
static void update_config(const shared_data_t* shared, saved_data_t* dev_conf, const dispense_data_t* disp_d,
                          const uint8_t turning)
{
    if (shared == NULL || dev_conf == NULL || disp_d == NULL) return;
    dev_conf->cur_slot = shared->cur_slot;
    dev_conf->main_state = shared->cur_state;
    dev_conf->dispense_state = disp_d->sub_state;
    dev_conf->pills_dispensed = disp_d->pills_dispensed;
    dev_conf->turning = turning;
    dev_conf->steps_per_rev = shared->motor_status.steps_per_rev;
    dev_conf->offset = shared->motor_status.offset;
    dev_conf->reserved = 0;
}

// Restores config from EEPROM struct back to shared data struct
static void restore_config(shared_data_t* shared, const saved_data_t* dev_conf, dispense_data_t* disp_d)
{
    if (shared == NULL || dev_conf == NULL || disp_d == NULL) return;
    shared->cur_slot = dev_conf->cur_slot;
    shared->cur_state = dev_conf->main_state;
    disp_d->sub_state = WAIT_FOR_DOSE;
    disp_d->pills_dispensed = dev_conf->pills_dispensed; // Forcing the substate to wait for dose, when restoring
    shared->motor_status.steps_per_rev = dev_conf->steps_per_rev;
    shared->motor_status.offset = dev_conf->offset;
}

// Builds the status message once, prints it and writes it to the log.
// label = text before the state, e.g. "Boot" or "Change"
static void report(const char* label, const char* detail)
{
    if (label == NULL) return;
    char msg[LOG_MSG_BUF];
    const unsigned seconds = (unsigned)(time_us_64() / 1000000);
    int len = snprintf(msg, sizeof(msg), "%s %s %us", label, detail, seconds);
    if (len <= 0 || (size_t)len + 1 > sizeof(msg))
    {
        printf("Message build failed or too long\n");
        return;
    }
    printf("%s\n", msg);
    if (!log_write((const uint8_t*)msg, (size_t)len + 1)) printf("Failed to write log\n");
}
