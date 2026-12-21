/*
 * scheduler.c
 *
 * Description: Cooperative delta-queue scheduler with strictly O(1) SCH_Update
 *              and PRIMASK-based critical sections (no HAL calls).
 */

#include <stddef.h>
#include "stm32f1xx.h"
#include "scheduler.h"

uint8_t Error_code_G = ERROR_NONE;

static sTask SCH_tasks_G[SCH_MAX_TASKS];
static uint32_t g_task_count = 0U;
static uint32_t g_next_task_id = 1U;

static inline uint32_t sch_enter_critical(void)
{
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    return primask;
}

static inline void sch_exit_critical(uint32_t primask)
{
    __set_PRIMASK(primask);
}

static void sch_clear_slot(uint32_t index)
{
    SCH_tasks_G[index].pTask = NULL;
    SCH_tasks_G[index].Delay = 0U;
    SCH_tasks_G[index].Period = 0U;
    SCH_tasks_G[index].RunMe = 0U;
    SCH_tasks_G[index].TaskID = NO_TASK_ID;
}

/* Must be called with interrupts disabled (PRIMASK held). */
static uint8_t sch_insert_sorted(void (*pFunc)(void), uint32_t delay,
                                 uint32_t period, uint32_t task_id)
{
    uint32_t pos = 0U;

    if (g_task_count >= SCH_MAX_TASKS)
    {
        return 0U;
    }

    while (pos < g_task_count)
    {
        if (delay < SCH_tasks_G[pos].Delay)
        {
            break;
        }
        delay -= SCH_tasks_G[pos].Delay;
        pos++;
    }

    for (uint32_t i = g_task_count; i > pos; i--)
    {
        SCH_tasks_G[i] = SCH_tasks_G[i - 1U];
    }

    SCH_tasks_G[pos].pTask = pFunc;
    SCH_tasks_G[pos].Delay = delay;
    SCH_tasks_G[pos].Period = period;
    SCH_tasks_G[pos].RunMe = 0U;
    SCH_tasks_G[pos].TaskID = task_id;

    if (pos < g_task_count)
    {
        SCH_tasks_G[pos + 1U].Delay -= delay;
    }

    g_task_count++;
    return 1U;
}

void SCH_Init(void)
{
    uint32_t primask = sch_enter_critical();

    for (uint32_t i = 0U; i < SCH_MAX_TASKS; i++)
    {
        sch_clear_slot(i);
    }

    g_task_count = 0U;
    g_next_task_id = 1U;
    Error_code_G = ERROR_NONE;

    sch_exit_critical(primask);
}

uint32_t SCH_Add_Task(void (*pFunc)(void), uint32_t DELAY, uint32_t PERIOD)
{
    if (pFunc == NULL)
    {
        return NO_TASK_ID;
    }

    uint32_t primask = sch_enter_critical();

    if (g_task_count >= SCH_MAX_TASKS)
    {
        Error_code_G = ERROR_SCH_TOO_MANY_TASKS;
        sch_exit_critical(primask);
        return NO_TASK_ID;
    }

    uint32_t task_id = g_next_task_id++;
    if (g_next_task_id == NO_TASK_ID)
    {
        g_next_task_id = 1U;
    }

    if (sch_insert_sorted(pFunc, DELAY, PERIOD, task_id) == 0U)
    {
        Error_code_G = ERROR_SCH_TOO_MANY_TASKS;
        sch_exit_critical(primask);
        return NO_TASK_ID;
    }

    sch_exit_critical(primask);
    return task_id;
}

uint8_t SCH_Delete_Task(uint32_t taskID)
{
    if (taskID == NO_TASK_ID)
    {
        Error_code_G = ERROR_SCH_CANNOT_DELETE_TASK;
        return ERROR_SCH_CANNOT_DELETE_TASK;
    }

    uint32_t primask = sch_enter_critical();

    uint32_t pos = g_task_count;
    for (uint32_t i = 0U; i < g_task_count; i++)
    {
        if (SCH_tasks_G[i].TaskID == taskID)
        {
            pos = i;
            break;
        }
    }

    if (pos == g_task_count)
    {
        Error_code_G = ERROR_SCH_CANNOT_DELETE_TASK;
        sch_exit_critical(primask);
        return ERROR_SCH_CANNOT_DELETE_TASK;
    }

    uint32_t removed_delay = SCH_tasks_G[pos].Delay;

    for (uint32_t i = pos; i + 1U < g_task_count; i++)
    {
        SCH_tasks_G[i] = SCH_tasks_G[i + 1U];
    }

    g_task_count--;
    sch_clear_slot(g_task_count);

    if (pos < g_task_count)
    {
        SCH_tasks_G[pos].Delay += removed_delay;
    }

    sch_exit_critical(primask);
    return ERROR_NONE;
}

/* Strictly O(1): only inspects and updates the head task. */
void SCH_Update(void)
{
    if (g_task_count > 0U && SCH_tasks_G[0].pTask != NULL)
    {
        if (SCH_tasks_G[0].Delay > 0U)
        {
            SCH_tasks_G[0].Delay--;
        }
        if (SCH_tasks_G[0].Delay == 0U)
        {
            SCH_tasks_G[0].RunMe++;
        }
    }
}

void SCH_Dispatch_Tasks(void)
{
    while (1)
    {
        uint32_t primask = sch_enter_critical();

        if (g_task_count == 0U ||
            (SCH_tasks_G[0].Delay > 0U && SCH_tasks_G[0].RunMe == 0U))
        {
            sch_exit_critical(primask);
            break;
        }

        sTask current = SCH_tasks_G[0];

        /* Pop head element */
        for (uint32_t i = 0U; i + 1U < g_task_count; i++)
        {
            SCH_tasks_G[i] = SCH_tasks_G[i + 1U];
        }
        g_task_count--;
        sch_clear_slot(g_task_count);

        /* Re-insert periodic task before releasing lock */
        if (current.Period > 0U && current.pTask != NULL)
        {
            if (sch_insert_sorted(current.pTask, current.Period,
                                  current.Period, current.TaskID) == 0U)
            {
                Error_code_G = ERROR_SCH_TOO_MANY_TASKS;
            }
        }

        /* Never hold PRIMASK lock while executing user task */
        sch_exit_critical(primask);

        if (current.pTask != NULL)
        {
            current.pTask();
        }
    }
}
