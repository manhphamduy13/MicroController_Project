/*
 * lcd.h
 *
 * I2C PCF8574 LCD1602 driver with auto-probing and flicker-free refresh task.
 * CO3009 Traffic Light System - STM32F103RB
 */

#ifndef INC_LCD_H_
#define INC_LCD_H_

#include <stdint.h>

uint8_t lcd_scan_i2c(uint8_t *found, uint8_t max_count);
void lcd_init(void);
void lcd_clear(void);
void lcd_set_cursor(uint8_t row, uint8_t col);
void lcd_print_str(const char *str);
void lcd_print_int(int32_t value);
void lcd_task(void);     /* Non-blocking refresh; call every 250 ms */

#endif /* INC_LCD_H_ */
