/*
 * software_timer.c
 *
 * Description: Software Timer Implementation (CO3009 Standard)
 */

#include "software_timer.h"

static volatile uint32_t timer_counter[MAX_TIMERS] = {0U};
static volatile uint8_t timer_flag[MAX_TIMERS] = {0U};

void setTimer(uint8_t index, uint32_t duration_ms)
{
    if (index >= MAX_TIMERS)
    {
        return;
    }

    uint32_t ticks = duration_ms / TIMER_TICK_MS;
    if (duration_ms > 0U && ticks == 0U)
    {
        ticks = 1U;
    }

    timer_counter[index] = ticks;
    timer_flag[index] = 0U;
}

uint8_t isTimerExpired(uint8_t index)
{
    if (index >= MAX_TIMERS)
    {
        return 0U;
    }

    if (timer_flag[index] == 1U)
    {
        timer_flag[index] = 0U;
        return 1U;
    }
    return 0U;
}

void timerRun(void)
{
    for (uint8_t i = 0U; i < MAX_TIMERS; i++)
    {
        if (timer_counter[i] > 0U)
        {
            timer_counter[i]--;
            if (timer_counter[i] == 0U)
            {
                timer_flag[i] = 1U;
            }
        }
    }
}

void clearTimer(uint8_t index)
{
    if (index >= MAX_TIMERS)
    {
        return;
    }

    timer_counter[index] = 0U;
    timer_flag[index] = 0U;
}

uint32_t getTimerRemainingMs(uint8_t index)
{
    if (index >= MAX_TIMERS)
    {
        return 0U;
    }

    return timer_counter[index] * TIMER_TICK_MS;
}
