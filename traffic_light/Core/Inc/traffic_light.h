/*
 * traffic_light.h
 *
 * 2-bit traffic light module driver with double-GREEN safety interlock.
 * CO3009 Traffic Light System - STM32F103RB
 */

#ifndef INC_TRAFFIC_LIGHT_H_
#define INC_TRAFFIC_LIGHT_H_

#include <stdint.h>
#include "main.h"
#include "global.h"

typedef enum {
    TL_OFF = 0,
    TL_RED,
    TL_AMBER,
    TL_GREEN
} eTrafficColor;

#define ROAD_1  1U
#define ROAD_2  2U

void traffic_init(void);
void traffic_set(uint8_t road, eTrafficColor color);
void traffic_set_both(eTrafficColor r1, eTrafficColor r2);
void traffic_all_off(void);

#endif /* INC_TRAFFIC_LIGHT_H_ */
