/*
 * fsm_manual.c
 *
 * Description: Manual Mode Finite State Machine (CO3009)
 *              BTN_INC_NEXT advances safe phase:
 *                MAN_RED_GREEN -> MAN_RED_AMBER -> MAN_GREEN_RED ->
 *                MAN_AMBER_RED -> MAN_RED_GREEN.
 *              BTN_DEC_TOGGLE returns to the matching AUTO_* phase.
 *              BTN_MODE enters MODE_SET_RED tuning mode.
 *              Written with explicit inline transitions per main.pdf Section 4.3
 *              (no enter_* helper wrappers).
 *
 *              ZERO HAL_* calls in this file.
 */

#include "fsm_manual.h"
#include "global.h"
#include "traffic_light.h"
#include "button.h"
#include "software_timer.h"

#define TUNING_BLINK_MS 250U

void fsm_manual_run(void)
{
    switch (g_status)
    {
        case MAN_RED_GREEN:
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
                g_status = AUTO_RED_GREEN;
                traffic_set_both(TL_RED, TL_GREEN);
                clearTimer(TIMER_BLINK);
                setTimer(TIMER_TRAFFIC, g_time_green_ms);
                g_phase_remaining_s = (getTimerRemainingMs(TIMER_TRAFFIC) + 999U) / 1000U;
                button_clear_flag(BTN_INC_NEXT);
                button_clear_flag(BTN_SAVE);
                button_clear_flag(BTN_MODE);
            }
            else if (isButtonPressed(BTN_INC_NEXT))
            {
                g_status = MAN_RED_AMBER;
                traffic_set_both(TL_RED, TL_AMBER);
            }
            break;

        case MAN_RED_AMBER:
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
                g_status = AUTO_RED_AMBER;
                traffic_set_both(TL_RED, TL_AMBER);
                clearTimer(TIMER_BLINK);
                setTimer(TIMER_TRAFFIC, g_time_amber_ms);
                g_phase_remaining_s = (getTimerRemainingMs(TIMER_TRAFFIC) + 999U) / 1000U;
                button_clear_flag(BTN_INC_NEXT);
                button_clear_flag(BTN_SAVE);
                button_clear_flag(BTN_MODE);
            }
            else if (isButtonPressed(BTN_INC_NEXT))
            {
                g_status = MAN_GREEN_RED;
                traffic_set_both(TL_GREEN, TL_RED);
            }
            break;

        case MAN_GREEN_RED:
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
                g_status = AUTO_GREEN_RED;
                traffic_set_both(TL_GREEN, TL_RED);
                clearTimer(TIMER_BLINK);
                setTimer(TIMER_TRAFFIC, g_time_green_ms);
                g_phase_remaining_s = (getTimerRemainingMs(TIMER_TRAFFIC) + 999U) / 1000U;
                button_clear_flag(BTN_INC_NEXT);
                button_clear_flag(BTN_SAVE);
                button_clear_flag(BTN_MODE);
            }
            else if (isButtonPressed(BTN_INC_NEXT))
            {
                g_status = MAN_AMBER_RED;
                traffic_set_both(TL_AMBER, TL_RED);
            }
            break;

        case MAN_AMBER_RED:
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
                g_status = AUTO_AMBER_RED;
                traffic_set_both(TL_AMBER, TL_RED);
                clearTimer(TIMER_BLINK);
                setTimer(TIMER_TRAFFIC, g_time_amber_ms);
                g_phase_remaining_s = (getTimerRemainingMs(TIMER_TRAFFIC) + 999U) / 1000U;
                button_clear_flag(BTN_INC_NEXT);
                button_clear_flag(BTN_SAVE);
                button_clear_flag(BTN_MODE);
            }
            else if (isButtonPressed(BTN_INC_NEXT))
            {
                g_status = MAN_RED_GREEN;
                traffic_set_both(TL_RED, TL_GREEN);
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
