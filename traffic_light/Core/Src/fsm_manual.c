/*
 * fsm_manual.c
 *
 * Description: Manual Mode Finite State Machine (CO3009)
 *              BTN_INC_NEXT advances safe phase:
 *                MAN_RED_GREEN -> MAN_RED_AMBER -> MAN_GREEN_RED ->
 *                MAN_AMBER_RED -> MAN_RED_GREEN.
 *              BTN_DEC_TOGGLE returns to the matching AUTO_* phase.
 *              BTN_MODE enters MODE_SET_RED tuning mode.
 *
 *              ZERO HAL_* calls in this file.
 */

#include "fsm_manual.h"
#include "global.h"
#include "traffic_light.h"
#include "button.h"
#include "software_timer.h"

#define TUNING_BLINK_MS 250U

static uint32_t clamp_temp_sec(uint32_t ms)
{
    uint32_t sec = ms / 1000U;
    if (sec < MIN_TIME_SEC)
    {
        sec = MIN_TIME_SEC;
    }
    else if (sec > MAX_TIME_SEC)
    {
        sec = MAX_TIME_SEC;
    }
    return sec;
}

static void enter_tuning_set_red(void)
{
    g_temp_red_s   = clamp_temp_sec(g_time_red_ms);
    g_temp_amber_s = clamp_temp_sec(g_time_amber_ms);
    g_temp_green_s = clamp_temp_sec(g_time_green_ms);
    g_blink_on     = 1U;
    g_status       = MODE_SET_RED;
    traffic_set_both(TL_RED, TL_RED);
    clearTimer(TIMER_TRAFFIC);
    setTimer(TIMER_BLINK, TUNING_BLINK_MS);
    g_phase_remaining_s = 0U;
    button_clear_all();
}

static void enter_auto_state(eSystemState target, eTrafficColor r1, eTrafficColor r2, uint32_t duration_ms)
{
    g_status = target;
    traffic_set_both(r1, r2);
    clearTimer(TIMER_BLINK);
    setTimer(TIMER_TRAFFIC, duration_ms);
    g_phase_remaining_s = (getTimerRemainingMs(TIMER_TRAFFIC) + 999U) / 1000U;
    button_clear_flag(BTN_INC_NEXT);
    button_clear_flag(BTN_SAVE);
    button_clear_flag(BTN_MODE);
}

void fsm_manual_run(void)
{
    switch (g_status)
    {
        case MAN_RED_GREEN:
            if (isButtonPressed(BTN_MODE))
            {
                enter_tuning_set_red();
            }
            else if (isButtonPressed(BTN_DEC_TOGGLE))
            {
                enter_auto_state(AUTO_RED_GREEN, TL_RED, TL_GREEN, g_time_green_ms);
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
                enter_tuning_set_red();
            }
            else if (isButtonPressed(BTN_DEC_TOGGLE))
            {
                enter_auto_state(AUTO_RED_AMBER, TL_RED, TL_AMBER, g_time_amber_ms);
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
                enter_tuning_set_red();
            }
            else if (isButtonPressed(BTN_DEC_TOGGLE))
            {
                enter_auto_state(AUTO_GREEN_RED, TL_GREEN, TL_RED, g_time_green_ms);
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
                enter_tuning_set_red();
            }
            else if (isButtonPressed(BTN_DEC_TOGGLE))
            {
                enter_auto_state(AUTO_AMBER_RED, TL_AMBER, TL_RED, g_time_amber_ms);
            }
            else if (isButtonPressed(BTN_INC_NEXT))
            {
                g_status = MAN_RED_GREEN;
                traffic_set_both(TL_RED, TL_GREEN);
            }
            break;

        default:
            enter_auto_state(AUTO_RED_GREEN, TL_RED, TL_GREEN, g_time_green_ms);
            button_clear_all();
            break;
    }
}
