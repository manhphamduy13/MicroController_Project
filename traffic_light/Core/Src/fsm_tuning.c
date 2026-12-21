/*
 * fsm_tuning.c
 *
 * Description: Timing Configuration Mode Finite State Machine (CO3009)
 *              Cycles: MODE_SET_RED -> MODE_SET_AMBER -> MODE_SET_GREEN -> AUTO_RED_GREEN.
 *              - TIMER_BLINK (250 ms): toggles g_blink_on and blinks indicator lights.
 *              - BTN_DEC_TOGGLE (press or long-press): decrements g_temp_*_s (wraps MIN -> MAX).
 *              - BTN_INC_NEXT (press or long-press): increments g_temp_*_s (wraps MAX -> MIN).
 *              - BTN_SAVE: saves temp value into g_time_*_ms via global_enforce_timing(color)
 *                to preserve time_red == time_green + time_amber, and sets g_save_notice_flag = 1.
 *              - BTN_MODE: advances to next tuning state (discarding unsaved temp) or returns
 *                safely to AUTO_RED_GREEN.
 *
 *              ZERO HAL_* calls in this file.
 */

#include "fsm_tuning.h"
#include "global.h"
#include "traffic_light.h"
#include "button.h"
#include "software_timer.h"

#define TUNING_BLINK_MS     250U

#define COLOR_ID_RED        0U
#define COLOR_ID_AMBER      1U
#define COLOR_ID_GREEN      2U

static uint32_t dec_wrap_sec(uint32_t current)
{
    if (current <= MIN_TIME_SEC)
    {
        return MAX_TIME_SEC;
    }
    return current - 1U;
}

static uint32_t inc_wrap_sec(uint32_t current)
{
    if (current >= MAX_TIME_SEC)
    {
        return MIN_TIME_SEC;
    }
    return current + 1U;
}

static void discard_unsaved_temps(void)
{
    g_temp_red_s   = g_time_red_ms / 1000U;
    g_temp_amber_s = g_time_amber_ms / 1000U;
    g_temp_green_s = g_time_green_ms / 1000U;
}

static void apply_saved_timing(uint8_t color_id)
{
    global_enforce_timing(color_id);
    g_time_red_ms      = g_temp_red_s * 1000U;
    g_time_amber_ms    = g_temp_amber_s * 1000U;
    g_time_green_ms    = g_temp_green_s * 1000U;
    g_save_notice_flag = 1U;
}

static void apply_blink_output(eSystemState state)
{
    if (!g_blink_on)
    {
        traffic_set_both(TL_OFF, TL_OFF);
        return;
    }

    if (state == MODE_SET_RED)
    {
        traffic_set_both(TL_RED, TL_RED);
    }
    else if (state == MODE_SET_AMBER)
    {
        traffic_set_both(TL_AMBER, TL_AMBER);
    }
    else if (state == MODE_SET_GREEN)
    {
        /*
         * Safety invariant: NEVER illuminate both roads as TL_GREEN simultaneously.
         * While tuning GREEN duration, blink TL_GREEN on ROAD_1 with ROAD_2 kept TL_OFF
         * so the user gets clear 2 Hz visual feedback without ever creating a double-GREEN.
         */
        traffic_set_both(TL_GREEN, TL_OFF);
    }
    else
    {
        traffic_set_both(TL_OFF, TL_OFF);
    }
}

static void enter_auto_red_green(void)
{
    /* Discard any unsaved g_temp_*_s edits and guarantee red == green + amber. */
    discard_unsaved_temps();
    if (g_time_red_ms != (g_time_green_ms + g_time_amber_ms))
    {
        global_enforce_timing(COLOR_ID_GREEN);
        g_time_red_ms   = g_temp_red_s * 1000U;
        g_time_amber_ms = g_temp_amber_s * 1000U;
        g_time_green_ms = g_temp_green_s * 1000U;
    }
    g_status = AUTO_RED_GREEN;
    traffic_set_both(TL_RED, TL_GREEN);
    clearTimer(TIMER_BLINK);
    setTimer(TIMER_TRAFFIC, g_time_green_ms);
    g_phase_remaining_s = (getTimerRemainingMs(TIMER_TRAFFIC) + 999U) / 1000U;
    button_clear_all();
}

void fsm_tuning_run(void)
{
    switch (g_status)
    {
        case MODE_SET_RED:
            if (isButtonPressed(BTN_MODE))
            {
                discard_unsaved_temps();
                g_status   = MODE_SET_AMBER;
                g_blink_on = 1U;
                apply_blink_output(MODE_SET_AMBER);
                setTimer(TIMER_BLINK, TUNING_BLINK_MS);
                button_clear_flag(BTN_DEC_TOGGLE);
                button_clear_flag(BTN_INC_NEXT);
                button_clear_flag(BTN_SAVE);
            }
            else if (isButtonPressed(BTN_DEC_TOGGLE) || isButtonLongPressed(BTN_DEC_TOGGLE))
            {
                g_temp_red_s = dec_wrap_sec(g_temp_red_s);
            }
            else if (isButtonPressed(BTN_INC_NEXT) || isButtonLongPressed(BTN_INC_NEXT))
            {
                g_temp_red_s = inc_wrap_sec(g_temp_red_s);
            }
            else if (isButtonPressed(BTN_SAVE))
            {
                apply_saved_timing(COLOR_ID_RED);
            }
            else if (isTimerExpired(TIMER_BLINK))
            {
                g_blink_on = (uint8_t)!g_blink_on;
                apply_blink_output(MODE_SET_RED);
                setTimer(TIMER_BLINK, TUNING_BLINK_MS);
            }
            break;

        case MODE_SET_AMBER:
            if (isButtonPressed(BTN_MODE))
            {
                discard_unsaved_temps();
                g_status   = MODE_SET_GREEN;
                g_blink_on = 1U;
                apply_blink_output(MODE_SET_GREEN);
                setTimer(TIMER_BLINK, TUNING_BLINK_MS);
                button_clear_flag(BTN_DEC_TOGGLE);
                button_clear_flag(BTN_INC_NEXT);
                button_clear_flag(BTN_SAVE);
            }
            else if (isButtonPressed(BTN_DEC_TOGGLE) || isButtonLongPressed(BTN_DEC_TOGGLE))
            {
                g_temp_amber_s = dec_wrap_sec(g_temp_amber_s);
            }
            else if (isButtonPressed(BTN_INC_NEXT) || isButtonLongPressed(BTN_INC_NEXT))
            {
                g_temp_amber_s = inc_wrap_sec(g_temp_amber_s);
            }
            else if (isButtonPressed(BTN_SAVE))
            {
                apply_saved_timing(COLOR_ID_AMBER);
            }
            else if (isTimerExpired(TIMER_BLINK))
            {
                g_blink_on = (uint8_t)!g_blink_on;
                apply_blink_output(MODE_SET_AMBER);
                setTimer(TIMER_BLINK, TUNING_BLINK_MS);
            }
            break;

        case MODE_SET_GREEN:
            if (isButtonPressed(BTN_MODE))
            {
                enter_auto_red_green();
            }
            else if (isButtonPressed(BTN_DEC_TOGGLE) || isButtonLongPressed(BTN_DEC_TOGGLE))
            {
                g_temp_green_s = dec_wrap_sec(g_temp_green_s);
            }
            else if (isButtonPressed(BTN_INC_NEXT) || isButtonLongPressed(BTN_INC_NEXT))
            {
                g_temp_green_s = inc_wrap_sec(g_temp_green_s);
            }
            else if (isButtonPressed(BTN_SAVE))
            {
                apply_saved_timing(COLOR_ID_GREEN);
            }
            else if (isTimerExpired(TIMER_BLINK))
            {
                g_blink_on = (uint8_t)!g_blink_on;
                apply_blink_output(MODE_SET_GREEN);
                setTimer(TIMER_BLINK, TUNING_BLINK_MS);
            }
            break;

        default:
            enter_auto_red_green();
            break;
    }
}
