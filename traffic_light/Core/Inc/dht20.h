/*
 * dht20.h
 *
 * Non-blocking I2C driver for DHT20 / AHT20 temperature & humidity sensor.
 * CO3009 Traffic Light System - STM32F103RB
 */

#ifndef INC_DHT20_H_
#define INC_DHT20_H_

#include <stdint.h>

#define DHT20_I2C_ADDR_7BIT   0x38U
#define DHT20_I2C_ADDR        ((uint16_t)(DHT20_I2C_ADDR_7BIT << 1)) /* 0x70 for HAL */

void dht20_init(void);
void dht20_task(void);   /* Non-blocking state machine; call every 100 ms */

#endif /* INC_DHT20_H_ */
