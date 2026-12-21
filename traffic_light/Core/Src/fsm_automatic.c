/*
 * fsm_automatic.c
 *
 * Description: Automatic Mode Finite State Machine (CO3009)
 *              Cycles safely: AUTO_RED_GREEN -> AUTO_RED_AMBER ->
 *                             AUTO_GREEN_RED -> AUTO_AMBER_RED -> AUTO_RED_GREEN.
 *              Follows all 5 FSM rules from main.pdf Section 4.3 with explicit
 *              inline transitions (no enter_* helper wrappers):
 *              1. One arrow = one if.
 *              2. Assign target state explicitly.
 *              3. Re-arm all timers of the target state.
 *              4. Clear handled and stale unused button flags on transitions.
 *              5. Default branch falls back safely to AUTO_RED_GREEN.
 *
 *              ZERO HAL_* calls in this file.
 */

#include "fsm_automatic.h"
#include "global.h"
#include "traffic_light.h"
#include "button.h"
#include "software_timer.h"

#define TUNING_BLINK_MS 250U

void fsm_automatic_run(void)
{
    switch (g_status)
    {
        case SYS_INIT:
            g_status = AUTO_RED_GREEN;
            traffic_set_both(TL_RED, TL_GREEN);
            clearTimer(TIMER_BLINK);
            setTimer(TIMER_TRAFFIC, g_time_green_ms);
            g_phase_remaining_s = (getTimerRemainingMs(TIMER_TRAFFIC) + 999U) / 1000U;
            button_clear_all();
            break;

        case AUTO_RED_GREEN:
            g_phase_remaining_s = (getTimerRemainingMs(TIMER_TRAFFIC) + 999U) / 1000U;
            if (isButtonPressed(BTN_MODE))
            {
                g_temp_red_s   = g_time_red_ms / 1000U;
                g_temp_amber_s = g_time_amber_ms / 1000U;
                g_temp_green_s = g_time_green_ms / 1000U;
                if (g_temp_red_s < MIN_TIME_SEC)   { g_temp_red_s = MIN_TIME_SEC; }
                if (g_temp_red_s > MAX_TIME_SEC)   { g_temp_red_s = MAX_TIME_SEC; }
                if (g_temp_amber_s < MIN_TIME_SEC) { g_temp_amber_s = MIN_TIME_SEC; }
                if (g_temp_amber_s > MAX_TIME_SEC) { g_temp_amber_s = MAX_TIME_SEC; }
                if (g_temp_green_s < MIN_TIME_SEC) { g_temp_green_s = MIN_TIME_SEC; }
                if (g_temp_green_s > MAX_TIME_SEC) { g_temp_green_s = MAX_TIME_SEC; }
                g_blink_on = 1U;
                g_status   = MODE_SET_RED;
                traffic_set_both(TL_RED, TL_RED);
                clearTimer(TIMER_TRAFFIC);
                setTimer(TIMER_BLINK, TUNING_BLINK_MS);
                g_phase_remaining_s = 0U;
                button_clear_all();
            }
            else if (isButtonPressed(BTN_DEC_TOGGLE))
            {
                g_status = MAN_RED_GREEN;
                traffic_set_both(TL_RED, TL_GREEN);
                clearTimer(TIMER_TRAFFIC);
                clearTimer(TIMER_BLINK);
                g_phase_remaining_s = 0U;
                button_clear_flag(BTN_INC_NEXT);
                button_clear_flag(BTN_SAVE);
                button_clear_flag(BTN_MODE);
            }
            else if (isTimerExpired(TIMER_TRAFFIC))
            {
                g_status = AUTO_RED_AMBER;
                traffic_set_both(TL_RED, TL_AMBER);
                setTimer(TIMER_TRAFFIC, g_time_amber_ms);
                g_phase_remaining_s = (getTimerRemainingMs(TIMER_TRAFFIC) + 999U) / 1000U;
            }
            break;

        case AUTO_RED_AMBER:
            g_phase_remaining_s = (getTimerRemainingMs(TIMER_TRAFFIC) + 999U) / 1000U;
            if (isButtonPressed(BTN_MODE))
            {
                g_temp_red_s   = g_time_red_ms / 1000U;
                g_temp_amber_s = g_time_amber_ms / 1000U;
                g_temp_green_s = g_time_green_ms / 1000U;
                if (g_temp_red_s < MIN_TIME_SEC)   { g_temp_red_s = MIN_TIME_SEC; }
                if (g_temp_red_s > MAX_TIME_SEC)   { g_temp_red_s = MAX_TIME_SEC; }
                if (g_temp_amber_s < MIN_TIME_SEC) { g_temp_amber_s = MIN_TIME_SEC; }
                if (g_temp_amber_s > MAX_TIME_SEC) { g_temp_amber_s = MAX_TIME_SEC; }
                if (g_temp_green_s < MIN_TIME_SEC) { g_temp_green_s = MIN_TIME_SEC; }
                if (g_temp_green_s > MAX_TIME_SEC) { g_temp_green_s = MAX_TIME_SEC; }
                g_blink_on = 1U;
                g_status   = MODE_SET_RED;
                traffic_set_both(TL_RED, TL_RED);
                clearTimer(TIMER_TRAFFIC);
                setTimer(TIMER_BLINK, TUNING_BLINK_MS);
                g_phase_remaining_s = 0U;
                button_clear_all();
            }
            else if (isButtonPressed(BTN_DEC_TOGGLE))
            {
                g_status = MAN_RED_AMBER;
                traffic_set_both(TL_RED, TL_AMBER);
                clearTimer(TIMER_TRAFFIC);
                clearTimer(TIMER_BLINK);
                g_phase_remaining_s = 0U;
                button_clear_flag(BTN_INC_NEXT);
                button_clear_flag(BTN_SAVE);
                button_clear_flag(BTN_MODE);
            }
            else if (isTimerExpired(TIMER_TRAFFIC))
            {
                g_status = AUTO_GREEN_RED;
                traffic_set_both(TL_GREEN, TL_RED);
                setTimer(TIMER_TRAFFIC, g_time_green_ms);
                g_phase_remaining_s = (getTimerRemainingMs(TIMER_TRAFFIC) + 999U) / 1000U;
            }
            break;

        case AUTO_GREEN_RED:
            g_phase_remaining_s = (getTimerRemainingMs(TIMER_TRAFFIC) + 999U) / 1000U;
            if (isButtonPressed(BTN_MODE))
            {
                g_temp_red_s   = g_time_red_ms / 1000U;
                g_temp_amber_s = g_time_amber_ms / 1000U;
                g_temp_green_s = g_time_green_ms / 1000U;
                if (g_temp_red_s < MIN_TIME_SEC)   { g_temp_red_s = MIN_TIME_SEC; }
                if (g_temp_red_s > MAX_TIME_SEC)   { g_temp_red_s = MAX_TIME_SEC; }
                if (g_temp_amber_s < MIN_TIME_SEC) { g_temp_amber_s = MIN_TIME_SEC; }
                if (g_temp_amber_s > MAX_TIME_SEC) { g_temp_amber_s = MAX_TIME_SEC; }
                if (g_temp_green_s < MIN_TIME_SEC) { g_temp_green_s = MIN_TIME_SEC; }
                if (g_temp_green_s > MAX_TIME_SEC) { g_temp_green_s = MAX_TIME_SEC; }
                g_blink_on = 1U;
                g_status   = MODE_SET_RED;
                traffic_set_both(TL_RED, TL_RED);
                clearTimer(TIMER_TRAFFIC);
                setTimer(TIMER_BLINK, TUNING_BLINK_MS);
                g_phase_remaining_s = 0U;
                button_clear_all();
            }
            else if (isButtonPressed(BTN_DEC_TOGGLE))
            {
                g_status = MAN_GREEN_RED;
                traffic_set_both(TL_GREEN, TL_RED);
                clearTimer(TIMER_TRAFFIC);
                clearTimer(TIMER_BLINK);
                g_phase_remaining_s = 0U;
                button_clear_flag(BTN_INC_NEXT);
                button_clear_flag(BTN_SAVE);
                button_clear_flag(BTN_MODE);
            }
            else if (isTimerExpired(TIMER_TRAFFIC))
            {
                g_status = AUTO_AMBER_RED;
                traffic_set_both(TL_AMBER, TL_RED);
                setTimer(TIMER_TRAFFIC, g_time_amber_ms);
                g_phase_remaining_s = (getTimerRemainingMs(TIMER_TRAFFIC) + 999U) / 1000U;
            }
            break;

        case AUTO_AMBER_RED:
            g_phase_remaining_s = (getTimerRemainingMs(TIMER_TRAFFIC) + 999U) / 1000U;
            if (isButtonPressed(BTN_MODE))
            {
                g_temp_red_s   = g_time_red_ms / 1000U;
                g_temp_amber_s = g_time_amber_ms / 1000U;
                g_temp_green_s = g_time_green_ms / 1000U;
                if (g_temp_red_s < MIN_TIME_SEC)   { g_temp_red_s = MIN_TIME_SEC; }
                if (g_temp_red_s > MAX_TIME_SEC)   { g_temp_red_s = MAX_TIME_SEC; }
                if (g_temp_amber_s < MIN_TIME_SEC) { g_temp_amber_s = MIN_TIME_SEC; }
                if (g_temp_amber_s > MAX_TIME_SEC) { g_temp_amber_s = MAX_TIME_SEC; }
                if (g_temp_green_s < MIN_TIME_SEC) { g_temp_green_s = MIN_TIME_SEC; }
                if (g_temp_green_s > MAX_TIME_SEC) { g_temp_green_s = MAX_TIME_SEC; }
                g_blink_on = 1U;
                g_status   = MODE_SET_RED;
                traffic_set_both(TL_RED, TL_RED);
                clearTimer(TIMER_TRAFFIC);
                setTimer(TIMER_BLINK, TUNING_BLINK_MS);
                g_phase_remaining_s = 0U;
                button_clear_all();
            }
            else if (isButtonPressed(BTN_DEC_TOGGLE))
            {
                g_status = MAN_AMBER_RED;
                traffic_set_both(TL_AMBER, TL_RED);
                clearTimer(TIMER_TRAFFIC);
                clearTimer(TIMER_BLINK);
                g_phase_remaining_s = 0U;
                button_clear_flag(BTN_INC_NEXT);
                button_clear_flag(BTN_SAVE);
                button_clear_flag(BTN_MODE);
            }
            else if (isTimerExpired(TIMER_TRAFFIC))
            {
                g_status = AUTO_RED_GREEN;
                traffic_set_both(TL_RED, TL_GREEN);
                clearTimer(TIMER_BLINK);
                setTimer(TIMER_TRAFFIC, g_time_green_ms);
                g_phase_remaining_s = (getTimerRemainingMs(TIMER_TRAFFIC) + 999U) / 1000U;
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
