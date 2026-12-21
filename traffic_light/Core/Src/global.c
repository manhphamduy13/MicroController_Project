/*
 * global.c
 *
 * Description: Definitions and initialization of shared system state
 *              for the CO3009 Traffic Light project.
 */

#include "global.h"

volatile eSystemState g_status = SYS_INIT;

uint32_t g_time_red_ms = DEFAULT_RED_SEC * 1000U;
uint32_t g_time_amber_ms = DEFAULT_AMBER_SEC * 1000U;
uint32_t g_time_green_ms = DEFAULT_GREEN_SEC * 1000U;

uint32_t g_temp_red_s = DEFAULT_RED_SEC;
uint32_t g_temp_amber_s = DEFAULT_AMBER_SEC;
uint32_t g_temp_green_s = DEFAULT_GREEN_SEC;

float g_temperature_c = 0.0f;
float g_humidity_pct = 0.0f;
uint8_t g_dht20_ok = 0U;

uint8_t g_lcd_ok = 0U;
uint8_t g_lcd_addr_7bit = 0U;

uint8_t g_save_notice_flag = 0U;
uint8_t g_blink_on = 0U;
uint32_t g_phase_remaining_s = 0U;

static uint32_t clamp_sec(uint32_t value, uint32_t min_val, uint32_t max_val)
{
    if (value < min_val)
    {
        return min_val;
    }
    if (value > max_val)
    {
        return max_val;
    }
    return value;
}

void global_init(void)
{
    g_status = SYS_INIT;

    g_time_red_ms = DEFAULT_RED_SEC * 1000U;
    g_time_amber_ms = DEFAULT_AMBER_SEC * 1000U;
    g_time_green_ms = DEFAULT_GREEN_SEC * 1000U;

    g_temp_red_s = DEFAULT_RED_SEC;
    g_temp_amber_s = DEFAULT_AMBER_SEC;
    g_temp_green_s = DEFAULT_GREEN_SEC;

    g_temperature_c = 0.0f;
    g_humidity_pct = 0.0f;
    g_dht20_ok = 0U;

    g_lcd_ok = 0U;
    g_lcd_addr_7bit = 0U;

    g_save_notice_flag = 0U;
    g_blink_on = 0U;
    g_phase_remaining_s = 0U;
}

void global_enforce_timing(uint8_t changed_color)
{
    g_temp_red_s = clamp_sec(g_temp_red_s, MIN_TIME_SEC, MAX_TIME_SEC);
    g_temp_amber_s = clamp_sec(g_temp_amber_s, MIN_TIME_SEC, MAX_TIME_SEC);
    g_temp_green_s = clamp_sec(g_temp_green_s, MIN_TIME_SEC, MAX_TIME_SEC);

    switch (changed_color)
    {
    case 0U: /* Red changed: keep amber if possible, adjust green (then amber) */
        g_temp_red_s = clamp_sec(g_temp_red_s, 2U * MIN_TIME_SEC, MAX_TIME_SEC);
        if (g_temp_red_s > g_temp_amber_s + MIN_TIME_SEC)
        {
            g_temp_green_s = g_temp_red_s - g_temp_amber_s;
        }
        else
        {
            g_temp_green_s = MIN_TIME_SEC;
            g_temp_amber_s = g_temp_red_s - g_temp_green_s;
        }
        break;

    case 1U: /* Amber changed: recompute red, shrink green if red exceeds MAX */
        g_temp_amber_s = clamp_sec(g_temp_amber_s, MIN_TIME_SEC, MAX_TIME_SEC - MIN_TIME_SEC);
        if (g_temp_green_s + g_temp_amber_s > MAX_TIME_SEC)
        {
            g_temp_green_s = MAX_TIME_SEC - g_temp_amber_s;
        }
        g_temp_red_s = g_temp_green_s + g_temp_amber_s;
        break;

    case 2U: /* Green changed: recompute red, shrink amber if red exceeds MAX */
        g_temp_green_s = clamp_sec(g_temp_green_s, MIN_TIME_SEC, MAX_TIME_SEC - MIN_TIME_SEC);
        if (g_temp_green_s + g_temp_amber_s > MAX_TIME_SEC)
        {
            g_temp_amber_s = MAX_TIME_SEC - g_temp_green_s;
        }
        g_temp_red_s = g_temp_green_s + g_temp_amber_s;
        break;

    default:
        /* Fallback: preserve green + amber = red */
        g_temp_amber_s = clamp_sec(g_temp_amber_s, MIN_TIME_SEC, MAX_TIME_SEC - MIN_TIME_SEC);
        if (g_temp_green_s + g_temp_amber_s > MAX_TIME_SEC)
        {
            g_temp_green_s = MAX_TIME_SEC - g_temp_amber_s;
        }
        g_temp_red_s = g_temp_green_s + g_temp_amber_s;
        break;
    }
}
