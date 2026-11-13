/*
 * software_timer.h
 *
 * Description: Software Timer Module (CO3009 Standard)
 */

#ifndef INC_SOFTWARE_TIMER_H_
#define INC_SOFTWARE_TIMER_H_

#include <stdint.h>

#define TIMER_TICK_MS   10   /* Chu kỳ ngắt TIM2: 10 ms */
#define MAX_TIMERS      10   /* Số lượng software timer tối đa */

/* Gợi ý ID timer cho các module */
#define TIMER_TRAFFIC   0    /* Đếm chu kỳ đèn giao thông */
#define TIMER_BLINK     1    /* Nhấp nháy đèn khi tuning (ví dụ: 500ms) */
#define TIMER_SENSOR    2    /* Chu kỳ đọc DHT20 (ví dụ: 1000ms) */
#define TIMER_LCD       3    /* Chu kỳ cập nhật LCD */
#define TIMER_BUTTON    4    /* Quét nút bấm */

void setTimer(uint8_t index, uint32_t duration_ms);
uint8_t isTimerExpired(uint8_t index);
void timerRun(void);

#endif /* INC_SOFTWARE_TIMER_H_ */
