/*
 * lcd.c
 *
 * I2C PCF8574 LCD1602 driver (HD44780 4-bit mode via I2C expander).
 * Standard PCF8574 pinout: P0=RS, P1=RW, P2=EN, P3=Backlight, P4..P7=D4..D7.
 * HAL_Delay() is used ONLY inside lcd_init() before the scheduler starts.
 * lcd_task() is completely non-blocking and updates full 16-char padded lines
 * to prevent lcd_clear() flicker.
 * CO3009 Traffic Light System - STM32F103RB
 */

#include "lcd.h"
#include "main.h"
#include "global.h"
#include "dht20.h"
#include <stdio.h>
#include <string.h>

extern I2C_HandleTypeDef hi2c1;

#define LCD_I2C_TIMEOUT_MS   20U
#define LCD_BACKLIGHT        0x08U
#define LCD_ENABLE           0x04U
#define LCD_RS_DATA          0x01U
#define LCD_RS_CMD           0x00U
#define LCD_COLS             16U
#define LCD_SAVE_TICKS       6U    /* 6 * 250 ms = 1.5 s "SAVED!" banner */

/* OhStem I2C LCD1602 silkscreen address is 0x21 (probed first); others as fallback */
static const uint8_t s_lcd_probe_addrs[] = {
    0x21U, 0x27U, 0x3FU, 0x20U, 0x22U, 0x23U, 0x24U, 0x25U, 0x26U
};

static char    s_prev_line1[LCD_COLS + 1U];
static char    s_prev_line2[LCD_COLS + 1U];
static uint8_t s_save_notice_ticks = 0U;

static HAL_StatusTypeDef lcd_write_nibble(uint8_t nibble, uint8_t rs_flag)
{
    uint8_t data = (uint8_t)((nibble & 0xF0U) | LCD_BACKLIGHT | rs_flag);
    uint8_t seq[2];
    seq[0] = (uint8_t)(data | LCD_ENABLE);
    seq[1] = data;

    return HAL_I2C_Master_Transmit(&hi2c1,
                                   (uint16_t)(g_lcd_addr_7bit << 1),
                                   seq, 2U, LCD_I2C_TIMEOUT_MS);
}

static HAL_StatusTypeDef lcd_write_byte(uint8_t value, uint8_t rs_flag)
{
    if (g_lcd_ok == 0U) {
        return HAL_ERROR;
    }

    uint8_t high = (uint8_t)((value & 0xF0U) | LCD_BACKLIGHT | rs_flag);
    uint8_t low  = (uint8_t)(((value << 4) & 0xF0U) | LCD_BACKLIGHT | rs_flag);
    uint8_t seq[4] = {
        (uint8_t)(high | LCD_ENABLE),
        high,
        (uint8_t)(low | LCD_ENABLE),
        low
    };

    HAL_StatusTypeDef st = HAL_I2C_Master_Transmit(
        &hi2c1, (uint16_t)(g_lcd_addr_7bit << 1),
        seq, 4U, LCD_I2C_TIMEOUT_MS);

    if (st != HAL_OK) {
        g_lcd_ok = 0U;
    }
    return st;
}

static void lcd_send_cmd(uint8_t cmd)
{
    (void)lcd_write_byte(cmd, LCD_RS_CMD);
}

static void lcd_send_data(uint8_t data)
{
    (void)lcd_write_byte(data, LCD_RS_DATA);
}

static void pad_line16(char *line)
{
    size_t len = strlen(line);
    if (len > LCD_COLS) {
        len = LCD_COLS;
    }
    while (len < LCD_COLS) {
        line[len++] = ' ';
    }
    line[LCD_COLS] = '\0';
}

uint8_t lcd_scan_i2c(uint8_t *found, uint8_t max_count)
{
    uint8_t count = 0U;

    for (uint8_t addr = 0x08U; addr <= 0x77U; addr++) {
        if (HAL_I2C_IsDeviceReady(&hi2c1, (uint16_t)(addr << 1),
                                  1U, 10U) == HAL_OK) {
            if ((found != NULL) && (count < max_count)) {
                found[count] = addr;
            }
            count++;
        }
    }
    return count;
}

void lcd_init(void)
{
    uint8_t num_candidates = (uint8_t)(sizeof(s_lcd_probe_addrs) / sizeof(s_lcd_probe_addrs[0]));

    g_lcd_ok        = 0U;
    g_lcd_addr_7bit = 0U;
    s_save_notice_ticks = 0U;
    memset(s_prev_line1, 0, sizeof(s_prev_line1));
    memset(s_prev_line2, 0, sizeof(s_prev_line2));

    /* Auto-probe common PCF8574 addresses (skip DHT20 at 0x38) */
    for (uint8_t i = 0U; i < num_candidates; i++) {
        uint8_t addr = s_lcd_probe_addrs[i];
        if (addr == DHT20_I2C_ADDR_7BIT) {
            continue;
        }
        if (HAL_I2C_IsDeviceReady(&hi2c1, (uint16_t)(addr << 1),
                                  2U, 10U) == HAL_OK) {
            g_lcd_addr_7bit = addr;
            g_lcd_ok        = 1U;
            break;
        }
    }

    if (g_lcd_ok == 0U) {
        return;
    }

    /* HD44780 4-bit initialization sequence (HAL_Delay allowed here only) */
    HAL_Delay(50);
    (void)lcd_write_nibble(0x30U, LCD_RS_CMD);
    HAL_Delay(5);
    (void)lcd_write_nibble(0x30U, LCD_RS_CMD);
    HAL_Delay(1);
    (void)lcd_write_nibble(0x30U, LCD_RS_CMD);
    HAL_Delay(1);
    (void)lcd_write_nibble(0x20U, LCD_RS_CMD); /* Switch to 4-bit mode */
    HAL_Delay(1);

    lcd_send_cmd(0x28U); /* Function set: 4-bit, 2 lines, 5x8 font */
    lcd_send_cmd(0x08U); /* Display OFF */
    lcd_send_cmd(0x01U); /* Clear display */
    HAL_Delay(2);
    lcd_send_cmd(0x06U); /* Entry mode: increment cursor, no shift */
    lcd_send_cmd(0x0CU); /* Display ON, cursor OFF, blink OFF */
}

void lcd_clear(void)
{
    if (g_lcd_ok == 0U) {
        return;
    }
    lcd_send_cmd(0x01U);
    memset(s_prev_line1, 0, sizeof(s_prev_line1));
    memset(s_prev_line2, 0, sizeof(s_prev_line2));
}

void lcd_set_cursor(uint8_t row, uint8_t col)
{
    if (g_lcd_ok == 0U) {
        return;
    }
    if (col >= LCD_COLS) {
        col = (uint8_t)(LCD_COLS - 1U);
    }
    uint8_t addr = (row == 0U) ? (uint8_t)(0x80U + col) : (uint8_t)(0xC0U + col);
    lcd_send_cmd(addr);
}

void lcd_print_str(const char *str)
{
    if ((g_lcd_ok == 0U) || (str == NULL)) {
        return;
    }
    while (*str != '\0') {
        lcd_send_data((uint8_t)(*str));
        str++;
    }
}

void lcd_print_int(int32_t value)
{
    char buf[12];
    (void)snprintf(buf, sizeof(buf), "%ld", (long)value);
    lcd_print_str(buf);
}

static void format_line1(char *line)
{
    uint32_t rem = g_phase_remaining_s;
    uint32_t amber_s = g_time_amber_ms / 1000U;
    uint32_t r1_red_rem = rem + amber_s;

    if (rem > 99U) {
        rem = 99U;
    }
    if (r1_red_rem > 99U) {
        r1_red_rem = 99U;
    }

    switch (g_status) {
    case SYS_INIT:
        (void)snprintf(line, LCD_COLS + 1U, "INIT  TRAFFIC   ");
        break;
    case AUTO_RED_GREEN:
        /* Show full Road 1 RED countdown (green + amber phase) */
        (void)snprintf(line, LCD_COLS + 1U, "AUTO R1 RED %02lus ", (unsigned long)r1_red_rem);
        break;
    case AUTO_RED_AMBER:
        /* Continue Road 1 RED countdown seamlessly */
        (void)snprintf(line, LCD_COLS + 1U, "AUTO R1 RED %02lus ", (unsigned long)rem);
        break;
    case AUTO_GREEN_RED:
        (void)snprintf(line, LCD_COLS + 1U, "AUTO R1 GRE %02lus ", (unsigned long)rem);
        break;
    case AUTO_AMBER_RED:
        (void)snprintf(line, LCD_COLS + 1U, "AUTO R1 YEL %02lus ", (unsigned long)rem);
        break;
    case MAN_RED_GREEN:
        (void)snprintf(line, LCD_COLS + 1U, "MAN  R1-G2      ");
        break;
    case MAN_RED_AMBER:
        (void)snprintf(line, LCD_COLS + 1U, "MAN  R1-A2      ");
        break;
    case MAN_GREEN_RED:
        (void)snprintf(line, LCD_COLS + 1U, "MAN  G1-R2      ");
        break;
    case MAN_AMBER_RED:
        (void)snprintf(line, LCD_COLS + 1U, "MAN  A1-R2      ");
        break;
    case MODE_SET_RED:
        (void)snprintf(line, LCD_COLS + 1U, "SET RED:   %02lus  ",
                       (unsigned long)(g_temp_red_s % 100U));
        break;
    case MODE_SET_AMBER:
        (void)snprintf(line, LCD_COLS + 1U, "SET AMBER: %02lus  ",
                       (unsigned long)(g_temp_amber_s % 100U));
        break;
    case MODE_SET_GREEN:
        (void)snprintf(line, LCD_COLS + 1U, "SET GREEN: %02lus  ",
                       (unsigned long)(g_temp_green_s % 100U));
        break;
    default:
        (void)snprintf(line, LCD_COLS + 1U, "TRAFFIC SYSTEM  ");
        break;
    }

    pad_line16(line);
}

static void format_line2(char *line)
{
    /* Trigger brief "SAVED!" banner when tuning settings are saved */
    if (g_save_notice_flag != 0U) {
        g_save_notice_flag  = 0U;
        s_save_notice_ticks = LCD_SAVE_TICKS;
    }

    /* Convert floats with integer math to avoid newlib-nano %f dependency */
    int32_t temp_x10 = (int32_t)(g_temperature_c * 10.0f);
    int32_t t_abs    = (temp_x10 < 0) ? -temp_x10 : temp_x10;
    uint32_t t_int   = (uint32_t)(t_abs / 10);
    uint32_t t_frac  = (uint32_t)(t_abs % 10);
    if (t_int > 99U) {
        t_int = 99U;
    }
    int32_t h_int    = (int32_t)(g_humidity_pct + 0.5f);
    if (h_int < 0) {
        h_int = 0;
    } else if (h_int > 99) {
        h_int = 99;
    }
    uint32_t h_u = (uint32_t)h_int;

    if (s_save_notice_ticks > 0U) {
        s_save_notice_ticks--;
        if (g_dht20_ok != 0U) {
            if (temp_x10 < 0) {
                (void)snprintf(line, LCD_COLS + 1U, "SAVED! T:-%2u.%uC",
                               (unsigned int)(t_int % 100U),
                               (unsigned int)(t_frac % 10U));
            } else {
                (void)snprintf(line, LCD_COLS + 1U, "SAVED!  T:%2u.%1uC",
                               (unsigned int)(t_int % 100U),
                               (unsigned int)(t_frac % 10U));
            }
        } else {
            (void)snprintf(line, LCD_COLS + 1U, "SAVED!          ");
        }
    } else if (g_dht20_ok != 0U) {
        if (temp_x10 < 0) {
            (void)snprintf(line, LCD_COLS + 1U, "T:-%2u.%uC H:%2u%%",
                           (unsigned int)(t_int % 100U),
                           (unsigned int)(t_frac % 10U),
                           (unsigned int)(h_u % 100U));
        } else {
            (void)snprintf(line, LCD_COLS + 1U, "T:%2u.%1uC  H:%2u%%",
                           (unsigned int)(t_int % 100U),
                           (unsigned int)(t_frac % 10U),
                           (unsigned int)(h_u % 100U));
        }
    } else {
        (void)snprintf(line, LCD_COLS + 1U, "DHT20: NO RESP  ");
    }

    pad_line16(line);
}

void lcd_task(void)
{
    if (g_lcd_ok == 0U) {
        return;
    }

    char line1[LCD_COLS + 1U];
    char line2[LCD_COLS + 1U];

    format_line1(line1);
    format_line2(line2);

    if (strcmp(line1, s_prev_line1) != 0) {
        lcd_set_cursor(0U, 0U);
        lcd_print_str(line1);
        memcpy(s_prev_line1, line1, sizeof(line1));
    }

    if ((g_lcd_ok != 0U) && (strcmp(line2, s_prev_line2) != 0)) {
        lcd_set_cursor(1U, 0U);
        lcd_print_str(line2);
        memcpy(s_prev_line2, line2, sizeof(line2));
    }
}
