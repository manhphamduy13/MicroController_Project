/*
 * traffic_light.c
 *
 * 2-bit traffic light driver using configurable truth table.
 * Enforces safety invariant: ROAD_1 and ROAD_2 can NEVER both be TL_GREEN.
 * This module is one of the only layers permitted to call HAL_GPIO_WritePin.
 * CO3009 Traffic Light System - STM32F103RB
 */

#include "traffic_light.h"

typedef struct {
    GPIO_PinState pin_a;
    GPIO_PinState pin_b;
} sTrafficSignal;

/*
 * ============================================================================
 * 2-BIT SIGNAL COMBINATION TABLE (Verified from ACLAB_HCMUT Module Silkscreen)
 * ============================================================================
 * Printed directly on the PCB ("AB-LED"):
 *   TL_OFF   = (A=0, B=0)  -> RESET, RESET  (00 - OFF)
 *   TL_AMBER = (A=0, B=1)  -> RESET, SET    (01 - YEL)
 *   TL_GREEN = (A=1, B=0)  -> SET,   RESET  (10 - GRE)
 *   TL_RED   = (A=1, B=1)  -> SET,   SET    (11 - RED)
 *
 * If your module differs, swap the { pin_a, pin_b } entries below.
 */
static const sTrafficSignal s_signal_table[4] = {
    [TL_OFF]   = { GPIO_PIN_RESET, GPIO_PIN_RESET },
    [TL_RED]   = { GPIO_PIN_SET,   GPIO_PIN_SET   },
    [TL_AMBER] = { GPIO_PIN_RESET, GPIO_PIN_SET   },
    [TL_GREEN] = { GPIO_PIN_SET,   GPIO_PIN_RESET }
};

static eTrafficColor s_road1_color = TL_OFF;
static eTrafficColor s_road2_color = TL_OFF;

static void write_road_pins(uint8_t road, eTrafficColor color)
{
    uint8_t idx = (uint8_t)color;
    if (idx > (uint8_t)TL_GREEN) {
        idx = (uint8_t)TL_OFF;
    }

    const sTrafficSignal *sig = &s_signal_table[idx];

    if (road == ROAD_1) {
        HAL_GPIO_WritePin(TL1_A_PORT, TL1_A_PIN, sig->pin_a);
        HAL_GPIO_WritePin(TL1_B_PORT, TL1_B_PIN, sig->pin_b);
        s_road1_color = (eTrafficColor)idx;
    } else if (road == ROAD_2) {
        HAL_GPIO_WritePin(TL2_A_PORT, TL2_A_PIN, sig->pin_a);
        HAL_GPIO_WritePin(TL2_B_PORT, TL2_B_PIN, sig->pin_b);
        s_road2_color = (eTrafficColor)idx;
    }
}

void traffic_init(void)
{
    traffic_all_off();
}

void traffic_set(uint8_t road, eTrafficColor color)
{
    if (road == ROAD_1) {
        traffic_set_both(color, s_road2_color);
    } else if (road == ROAD_2) {
        traffic_set_both(s_road1_color, color);
    }
}

void traffic_set_both(eTrafficColor r1, eTrafficColor r2)
{
    /* Safety invariant: NEVER allow both roads to show GREEN simultaneously */
    if ((r1 == TL_GREEN) && (r2 == TL_GREEN)) {
        r1 = TL_RED;
        r2 = TL_RED;
    }

    write_road_pins(ROAD_1, r1);
    write_road_pins(ROAD_2, r2);
}

void traffic_all_off(void)
{
    write_road_pins(ROAD_1, TL_OFF);
    write_road_pins(ROAD_2, TL_OFF);
}
