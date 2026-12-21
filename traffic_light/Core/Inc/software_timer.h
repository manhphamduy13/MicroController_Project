/*
 * software_timer.h
 *
 * Description: Software Timer Module (CO3009 Standard)
 */

#ifndef INC_SOFTWARE_TIMER_H_
#define INC_SOFTWARE_TIMER_H_

#include <stdint.h>

#define TIMER_TICK_MS   10U  /* TIM2 tick period: 10 ms */
#define MAX_TIMERS      10U  /* Maximum number of software timers */

/* Timer IDs for application modules */
#define TIMER_TRAFFIC   0U   /* Traffic light phase duration */
#define TIMER_BLINK     1U   /* LED blink interval during tuning */
#define TIMER_SENSOR    2U   /* DHT20 read interval */
#define TIMER_LCD       3U   /* LCD refresh interval */
#define TIMER_BUTTON    4U   /* Button scanning / helper timing */

void setTimer(uint8_t index, uint32_t duration_ms);
uint8_t isTimerExpired(uint8_t index);
void timerRun(void);
void clearTimer(uint8_t index);
uint32_t getTimerRemainingMs(uint8_t index);

#endif /* INC_SOFTWARE_TIMER_H_ */
