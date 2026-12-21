/*
 * scheduler.h
 *
 * Description: Cooperative delta-queue scheduler with O(1) SCH_Update
 *              (CO3009 Standard).
 */

#ifndef INC_SCHEDULER_H_
#define INC_SCHEDULER_H_

#include <stdint.h>

#define SCH_MAX_TASKS               20U
#define SCH_TICK_MS                 10U
#define NO_TASK_ID                  0U
#define MS_TO_TICKS(ms)             ((uint32_t)((ms) / SCH_TICK_MS))

/* Error codes */
#define ERROR_NONE                  0U
#define ERROR_SCH_TOO_MANY_TASKS    1U
#define ERROR_SCH_CANNOT_DELETE_TASK 2U

typedef struct {
    void (*pTask)(void);
    uint32_t Delay;
    uint32_t Period;
    uint8_t RunMe;
    uint32_t TaskID;
} sTask;

extern uint8_t Error_code_G;

void SCH_Init(void);
uint32_t SCH_Add_Task(void (*pFunc)(void), uint32_t DELAY, uint32_t PERIOD);
uint8_t SCH_Delete_Task(uint32_t taskID);
void SCH_Update(void);
void SCH_Dispatch_Tasks(void);

#endif /* INC_SCHEDULER_H_ */
