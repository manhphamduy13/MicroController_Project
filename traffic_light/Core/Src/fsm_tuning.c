/*
 * fsm_tuning.c
 *
 * Description: Timing Configuration Mode Finite State Machine (CO3009)
 *              Cycles: MODE_SET_RED -> MODE_SET_AMBER -> MODE_SET_GREEN -> AUTO_RED_GREEN.
 *              - TIMER_BLINK (250 ms): toggles g_blink_on and blinks indicator lights.
 *              - BTN_DEC_TOGGLE (press or long-press): decrements g_temp_*_s (wraps MIN -> MAX).
 *              - BTN_INC_NEXT (press or long-press): increments g_temp_*_s (wraps MAX -> MIN).
 *              - BTN_SAVE: enforces time_red == time_green + time_amber via
 *                global_enforce_timing(color), writes all 3 g_time_*_ms values,
 *                and sets g_save_notice_flag = 1.
 *              - BTN_MODE: advances to next tuning state (discarding unsaved temp) or returns
 *                safely to AUTO_RED_GREEN.
 *              Written with explicit inline transitions per main.pdf Section 4.3
 *              (no enter_* or transition helper wrappers).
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

void fsm_tuning_run(void)
{
    switch (g_status)
    {
        case MODE_SET_RED:
            if (isButtonPressed(BTN_MODE))
            {
                g_temp_red_s   = g_time_red_ms / 1000U;
                g_temp_amber_s = g_time_amber_ms / 1000U;
                g_temp_green_s = g_time_green_ms / 1000U;
                g_status       = MODE_SET_AMBER;
                g_blink_on     = 1U;
                traffic_set_both(TL_AMBER, TL_AMBER);
                setTimer(TIMER_BLINK, TUNING_BLINK_MS);
                button_clear_flag(BTN_DEC_TOGGLE);
                button_clear_flag(BTN_INC_NEXT);
                button_clear_flag(BTN_SAVE);
            }
            else if (isButtonPressed(BTN_DEC_TOGGLE) || isButtonLongPressed(BTN_DEC_TOGGLE))
            {
                g_temp_red_s = (g_temp_red_s <= MIN_TIME_SEC) ? MAX_TIME_SEC : (g_temp_red_s - 1U);
            }
            else if (isButtonPressed(BTN_INC_NEXT) || isButtonLongPressed(BTN_INC_NEXT))
            {
                g_temp_red_s = (g_temp_red_s >= MAX_TIME_SEC) ? MIN_TIME_SEC : (g_temp_red_s + 1U);
            }
            else if (isButtonPressed(BTN_SAVE))
            {
                global_enforce_timing(COLOR_ID_RED);
                g_time_red_ms      = g_temp_red_s * 1000U;
                g_time_amber_ms    = g_temp_amber_s * 1000U;
                g_time_green_ms    = g_temp_green_s * 1000U;
                g_save_notice_flag = 1U;
            }
            else if (isTimerExpired(TIMER_BLINK))
            {
                g_blink_on = (uint8_t)!g_blink_on;
                traffic_set_both(g_blink_on ? TL_RED : TL_OFF, g_blink_on ? TL_RED : TL_OFF);
                setTimer(TIMER_BLINK, TUNING_BLINK_MS);
            }
            break;

        case MODE_SET_AMBER:
            if (isButtonPressed(BTN_MODE))
            {
                g_temp_red_s   = g_time_red_ms / 1000U;
                g_temp_amber_s = g_time_amber_ms / 1000U;
                g_temp_green_s = g_time_green_ms / 1000U;
                g_status       = MODE_SET_GREEN;
                g_blink_on     = 1U;
                /*
                 * Safety invariant: NEVER illuminate both roads as TL_GREEN simultaneously.
                 * While tuning GREEN duration, blink TL_GREEN on ROAD_1 with ROAD_2 kept TL_OFF
                 * so the user gets clear 2 Hz visual feedback without ever creating a double-GREEN.
                 */
                traffic_set_both(TL_GREEN, TL_OFF);
                setTimer(TIMER_BLINK, TUNING_BLINK_MS);
                button_clear_flag(BTN_DEC_TOGGLE);
                button_clear_flag(BTN_INC_NEXT);
                button_clear_flag(BTN_SAVE);
            }
            else if (isButtonPressed(BTN_DEC_TOGGLE) || isButtonLongPressed(BTN_DEC_TOGGLE))
            {
                g_temp_amber_s = (g_temp_amber_s <= MIN_TIME_SEC) ? MAX_TIME_SEC : (g_temp_amber_s - 1U);
            }
            else if (isButtonPressed(BTN_INC_NEXT) || isButtonLongPressed(BTN_INC_NEXT))
            {
                g_temp_amber_s = (g_temp_amber_s >= MAX_TIME_SEC) ? MIN_TIME_SEC : (g_temp_amber_s + 1U);
            }
            else if (isButtonPressed(BTN_SAVE))
            {
                global_enforce_timing(COLOR_ID_AMBER);
                g_time_red_ms      = g_temp_red_s * 1000U;
                g_time_amber_ms    = g_temp_amber_s * 1000U;
                g_time_green_ms    = g_temp_green_s * 1000U;
                g_save_notice_flag = 1U;
            }
            else if (isTimerExpired(TIMER_BLINK))
            {
                g_blink_on = (uint8_t)!g_blink_on;
                traffic_set_both(g_blink_on ? TL_AMBER : TL_OFF, g_blink_on ? TL_AMBER : TL_OFF);
                setTimer(TIMER_BLINK, TUNING_BLINK_MS);
            }
            break;

        case MODE_SET_GREEN:
            if (isButtonPressed(BTN_MODE))
            {
                /* Discard any unsaved g_temp_*_s edits and guarantee red == green + amber. */
                g_temp_red_s   = g_time_red_ms / 1000U;
                g_temp_amber_s = g_time_amber_ms / 1000U;
                g_temp_green_s = g_time_green_ms / 1000U;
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
            else if (isButtonPressed(BTN_DEC_TOGGLE) || isButtonLongPressed(BTN_DEC_TOGGLE))
            {
                g_temp_green_s = (g_temp_green_s <= MIN_TIME_SEC) ? MAX_TIME_SEC : (g_temp_green_s - 1U);
            }
            else if (isButtonPressed(BTN_INC_NEXT) || isButtonLongPressed(BTN_INC_NEXT))
            {
                g_temp_green_s = (g_temp_green_s >= MAX_TIME_SEC) ? MIN_TIME_SEC : (g_temp_green_s + 1U);
            }
            else if (isButtonPressed(BTN_SAVE))
            {
                global_enforce_timing(COLOR_ID_GREEN);
                g_time_red_ms      = g_temp_red_s * 1000U;
                g_time_amber_ms    = g_temp_amber_s * 1000U;
                g_time_green_ms    = g_temp_green_s * 1000U;
                g_save_notice_flag = 1U;
            }
            else if (isTimerExpired(TIMER_BLINK))
            {
                g_blink_on = (uint8_t)!g_blink_on;
                /* Safety invariant: blink TL_GREEN only on ROAD_1, ROAD_2 kept TL_OFF. */
                traffic_set_both(g_blink_on ? TL_GREEN : TL_OFF, TL_OFF);
                setTimer(TIMER_BLINK, TUNING_BLINK_MS);
            }
            break;

        default:
            g_status = AUTO_RED_GREEN;
            traffic_set_both(TL_RED, TL_GREEN);
            clearTimer(TIMER_BLINK);
            setTimer(TIMER_TRAFFIC, g_time_green_ms);
            g_phase_remaining_s = (getTimerRemainingMs(TIMER_TRAFFIC) + 999U) / 1000U;
            button_clear_all();
            break;
    }
}
