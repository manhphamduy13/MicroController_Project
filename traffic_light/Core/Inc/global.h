/*
 * global.h
 *
 * Description: Global constants, hardware pin mapping, system states,
 *              and shared state variables for the CO3009 Traffic Light project.
 */

#ifndef INC_GLOBAL_H_
#define INC_GLOBAL_H_

#include <stdint.h>
#include "main.h"

/* Scheduler & system tick */
#define TICK_MS              10U

/* Button indices */
#define BTN_MODE             0U   /* D7 / PA8: Mode switch (1->2->3->4->1) */
#define BTN_DEC_TOGGLE       1U   /* D8 / PA9: Mode 1 Auto<->Manual; Mode 2/3/4 -1s */
#define BTN_INC_NEXT         2U   /* D9 / PC7: Manual next phase; Mode 2/3/4 +1s */
#define BTN_SAVE             3U   /* D10 / PB6: Mode 2/3/4 save value */
#define NUM_BUTTONS          4U

/* Timing configuration limits (seconds) */
#define MIN_TIME_SEC         1U
#define MAX_TIME_SEC         99U
#define DEFAULT_RED_SEC      5U
#define DEFAULT_AMBER_SEC    2U
#define DEFAULT_GREEN_SEC    3U

/* Traffic light output pins (from traffic_light.ioc) */
#define TL1_A_PORT           GPIOB
#define TL1_A_PIN            GPIO_PIN_3   /* D3 */
#define TL1_B_PORT           GPIOB
#define TL1_B_PIN            GPIO_PIN_5   /* D4 */
#define TL2_A_PORT           GPIOB
#define TL2_A_PIN            GPIO_PIN_4   /* D5 */
#define TL2_B_PORT           GPIOB
#define TL2_B_PIN            GPIO_PIN_10  /* D6 */

/* Push button input pins (Input Pull-Up, from traffic_light.ioc) */
#define BTN0_PORT            GPIOA
#define BTN0_PIN             GPIO_PIN_8   /* D7 */
#define BTN1_PORT            GPIOA
#define BTN1_PIN             GPIO_PIN_9   /* D8 */
#define BTN2_PORT            GPIOC
#define BTN2_PIN             GPIO_PIN_7   /* D9 */
#define BTN3_PORT            GPIOB
#define BTN3_PIN             GPIO_PIN_6   /* D10 */

/* System FSM states */
typedef enum {
    SYS_INIT = 0,
    AUTO_RED_GREEN,
    AUTO_RED_AMBER,
    AUTO_GREEN_RED,
    AUTO_AMBER_RED,
    MAN_RED_GREEN,
    MAN_RED_AMBER,
    MAN_GREEN_RED,
    MAN_AMBER_RED,
    MODE_SET_RED,
    MODE_SET_AMBER,
    MODE_SET_GREEN
} eSystemState;

/* Shared system state */
extern volatile eSystemState g_status;

/* Active phase durations (milliseconds) */
extern uint32_t g_time_red_ms;
extern uint32_t g_time_amber_ms;
extern uint32_t g_time_green_ms;

/* Temporary timing values while editing in MODE_SET_* (seconds) */
extern uint32_t g_temp_red_s;
extern uint32_t g_temp_amber_s;
extern uint32_t g_temp_green_s;

/* DHT20 sensor readings & status */
extern float g_temperature_c;
extern float g_humidity_pct;
extern uint8_t g_dht20_ok;

/* LCD status & detected 7-bit I2C address */
extern uint8_t g_lcd_ok;
extern uint8_t g_lcd_addr_7bit;

/* UI helper flags */
extern uint8_t g_save_notice_flag;
extern uint8_t g_blink_on;
extern uint32_t g_phase_remaining_s;

/* API */
void global_init(void);
void global_enforce_timing(uint8_t changed_color);

#endif /* INC_GLOBAL_H_ */
