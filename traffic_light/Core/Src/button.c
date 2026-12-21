/*
 * button.c
 *
 * Debounced push-button driver (3-sample debounce = 30 ms at 10 ms tick).
 * Detects short press and long press (>= 1000 ms, repeats every 500 ms).
 * This module is one of the only layers permitted to call HAL_GPIO_ReadPin.
 * CO3009 Traffic Light System - STM32F103RB
 */

#include "button.h"

#define BUTTON_LONG_PRESS_MS   1000U
#define BUTTON_REPEAT_MS       500U
#define BUTTON_LONG_TICKS      (BUTTON_LONG_PRESS_MS / TICK_MS)
#define BUTTON_REPEAT_TICKS    (BUTTON_REPEAT_MS / TICK_MS)

typedef struct {
    GPIO_TypeDef *port;
    uint16_t      pin;
} sButtonPin;

static const sButtonPin s_btn_pins[NUM_BUTTONS] = {
    [BTN_MODE]       = { BTN0_PORT, BTN0_PIN },
    [BTN_DEC_TOGGLE] = { BTN1_PORT, BTN1_PIN },
    [BTN_INC_NEXT]   = { BTN2_PORT, BTN2_PIN },
    [BTN_SAVE]       = { BTN3_PORT, BTN3_PIN }
};

/* 3-sample debounce shift registers (1 = pressed, 0 = released) */
static uint8_t  s_reg0[NUM_BUTTONS];
static uint8_t  s_reg1[NUM_BUTTONS];
static uint8_t  s_reg2[NUM_BUTTONS];
static uint8_t  s_stable_state[NUM_BUTTONS];

/* Event flags and hold timers */
static uint8_t  s_press_flag[NUM_BUTTONS];
static uint8_t  s_long_flag[NUM_BUTTONS];
static uint8_t  s_long_active[NUM_BUTTONS];
static uint16_t s_hold_ticks[NUM_BUTTONS];

static uint8_t read_raw_pressed(uint8_t index)
{
    GPIO_PinState state = HAL_GPIO_ReadPin(s_btn_pins[index].port,
                                           s_btn_pins[index].pin);
    return (state == BUTTON_ACTIVE_LEVEL) ? 1U : 0U;
}

void button_init(void)
{
    for (uint8_t i = 0U; i < NUM_BUTTONS; i++) {
        uint8_t raw = read_raw_pressed(i);
        s_reg0[i]         = raw;
        s_reg1[i]         = raw;
        s_reg2[i]         = raw;
        s_stable_state[i] = raw;
        s_press_flag[i]   = 0U;
        s_long_flag[i]    = 0U;
        s_long_active[i]  = 0U;
        s_hold_ticks[i]   = 0U;
    }
}

void button_reading(void)
{
    for (uint8_t i = 0U; i < NUM_BUTTONS; i++) {
        s_reg2[i] = s_reg1[i];
        s_reg1[i] = s_reg0[i];
        s_reg0[i] = read_raw_pressed(i);

        /* Accept state only when 3 consecutive samples match (30 ms) */
        if ((s_reg0[i] == s_reg1[i]) && (s_reg1[i] == s_reg2[i])) {
            if (s_reg0[i] != s_stable_state[i]) {
                s_stable_state[i] = s_reg0[i];
                s_hold_ticks[i]   = 0U;
                s_long_active[i]  = 0U;

                if (s_stable_state[i] == 1U) {
                    s_press_flag[i] = 1U;
                }
            } else if (s_stable_state[i] == 1U) {
                /* Button held down: handle initial long-press & auto-repeat */
                if (s_hold_ticks[i] < 0xFFFFU) {
                    s_hold_ticks[i]++;
                }

                if (s_long_active[i] == 0U) {
                    if (s_hold_ticks[i] >= BUTTON_LONG_TICKS) {
                        s_long_active[i] = 1U;
                        s_long_flag[i]   = 1U;
                        s_hold_ticks[i]  = 0U;
                    }
                } else {
                    if (s_hold_ticks[i] >= BUTTON_REPEAT_TICKS) {
                        s_long_flag[i]  = 1U;
                        s_hold_ticks[i] = 0U;
                    }
                }
            }
        }
    }
}

uint8_t isButtonPressed(uint8_t index)
{
    if (index >= NUM_BUTTONS) {
        return 0U;
    }
    if (s_press_flag[index] != 0U) {
        s_press_flag[index] = 0U;
        return 1U;
    }
    return 0U;
}

uint8_t isButtonLongPressed(uint8_t index)
{
    if (index >= NUM_BUTTONS) {
        return 0U;
    }
    if (s_long_flag[index] != 0U) {
        s_long_flag[index] = 0U;
        return 1U;
    }
    return 0U;
}

void button_clear_flag(uint8_t index)
{
    if (index >= NUM_BUTTONS) {
        return;
    }
    s_press_flag[index] = 0U;
    s_long_flag[index]  = 0U;
}

void button_clear_all(void)
{
    for (uint8_t i = 0U; i < NUM_BUTTONS; i++) {
        s_press_flag[i] = 0U;
        s_long_flag[i]  = 0U;
    }
}
