/*
 * button.h
 *
 * Debounced push-button driver (3-sample software debounce + long-press repeat).
 * CO3009 Traffic Light System - STM32F103RB
 */

#ifndef INC_BUTTON_H_
#define INC_BUTTON_H_

#include <stdint.h>
#include "main.h"
#include "global.h"

/*
 * Active logic level when a button is pressed.
 * Default: GPIO_PIN_RESET (active-low with internal Pull-Up).
 * Change to GPIO_PIN_SET here if your Grove button module is active-high
 * (verify during hardware check, Step 3.3).
 */
#define BUTTON_ACTIVE_LEVEL  GPIO_PIN_RESET

void button_init(void);
void button_reading(void);               /* Call every 10 ms from scheduler */
uint8_t isButtonPressed(uint8_t index);      /* Clears flag on read */
uint8_t isButtonLongPressed(uint8_t index);  /* Clears flag on read */
void button_clear_flag(uint8_t index);
void button_clear_all(void);

#endif /* INC_BUTTON_H_ */
