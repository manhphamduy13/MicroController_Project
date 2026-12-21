/*
 * dht20.c
 *
 * Non-blocking I2C driver for DHT20 / AHT20 temperature & humidity sensor.
 * 7-bit address: 0x38 (HAL shifted address: 0x70).
 * Called every 100 ms by scheduler; triggers measurement every 2000 ms (20 ticks),
 * waits >= 100 ms (1 tick), reads 7 bytes with 20 ms timeout, verifies busy bit
 * and CRC-8 (poly 0x31, init 0xFF). ZERO HAL_Delay() calls.
 * CO3009 Traffic Light System - STM32F103RB
 */

#include "dht20.h"
#include "main.h"
#include "global.h"

extern I2C_HandleTypeDef hi2c1;

#define DHT20_I2C_TIMEOUT_MS     20U
#define DHT20_PERIOD_TICKS       20U   /* 20 * 100 ms = 2000 ms between reads */
#define DHT20_WAIT_TICKS         1U    /* 1 * 100 ms = 100 ms (>= 80 ms spec) */
#define DHT20_MAX_BUSY_RETRIES   3U

typedef enum {
    DHT20_STATE_IDLE = 0,
    DHT20_STATE_WAIT_MEAS
} eDht20State;

static eDht20State s_state = DHT20_STATE_IDLE;
static uint8_t     s_idle_ticks = 0U;
static uint8_t     s_wait_ticks = 0U;
static uint8_t     s_busy_retries = 0U;

static uint8_t dht20_crc8(const uint8_t *data, uint8_t len)
{
    uint8_t crc = 0xFFU;
    for (uint8_t i = 0U; i < len; i++) {
        crc ^= data[i];
        for (uint8_t bit = 0U; bit < 8U; bit++) {
            if ((crc & 0x80U) != 0U) {
                crc = (uint8_t)((crc << 1) ^ 0x31U);
            } else {
                crc = (uint8_t)(crc << 1);
            }
        }
    }
    return crc;
}

void dht20_init(void)
{
    uint8_t status = 0U;

    g_temperature_c = 0.0f;
    g_humidity_pct  = 0.0f;
    g_dht20_ok      = 0U;

    s_state        = DHT20_STATE_IDLE;
    /* Start first measurement on the next 100 ms tick */
    s_idle_ticks   = (uint8_t)(DHT20_PERIOD_TICKS - 1U);
    s_wait_ticks   = 0U;
    s_busy_retries = 0U;

    /* Check readiness and calibration bit (status bit 3 == 1 means calibrated) */
    uint8_t cmd_status = 0x71U;
    if (HAL_I2C_Master_Transmit(&hi2c1, DHT20_I2C_ADDR, &cmd_status, 1U,
                                DHT20_I2C_TIMEOUT_MS) == HAL_OK) {
        if (HAL_I2C_Master_Receive(&hi2c1, DHT20_I2C_ADDR, &status, 1U,
                                   DHT20_I2C_TIMEOUT_MS) == HAL_OK) {
            if ((status & 0x08U) == 0U) {
                uint8_t cal_cmd[3] = { 0xBEU, 0x08U, 0x00U };
                (void)HAL_I2C_Master_Transmit(&hi2c1, DHT20_I2C_ADDR,
                                              cal_cmd, 3U,
                                              DHT20_I2C_TIMEOUT_MS);
            }
        }
    }
}

void dht20_task(void)
{
    switch (s_state) {
    case DHT20_STATE_IDLE:
        s_idle_ticks++;
        if (s_idle_ticks >= DHT20_PERIOD_TICKS) {
            s_idle_ticks = 0U;
            uint8_t trig_cmd[3] = { 0xACU, 0x33U, 0x00U };
            if (HAL_I2C_Master_Transmit(&hi2c1, DHT20_I2C_ADDR,
                                        trig_cmd, 3U,
                                        DHT20_I2C_TIMEOUT_MS) == HAL_OK) {
                s_wait_ticks   = 0U;
                s_busy_retries = 0U;
                s_state        = DHT20_STATE_WAIT_MEAS;
            } else {
                g_dht20_ok = 0U;
            }
        }
        break;

    case DHT20_STATE_WAIT_MEAS:
        s_wait_ticks++;
        if (s_wait_ticks >= DHT20_WAIT_TICKS) {
            uint8_t buf[7];
            if (HAL_I2C_Master_Receive(&hi2c1, DHT20_I2C_ADDR,
                                       buf, 7U,
                                       DHT20_I2C_TIMEOUT_MS) != HAL_OK) {
                g_dht20_ok = 0U;
                s_state    = DHT20_STATE_IDLE;
                break;
            }

            /* Check busy bit 7 */
            if ((buf[0] & 0x80U) != 0U) {
                s_busy_retries++;
                if (s_busy_retries >= DHT20_MAX_BUSY_RETRIES) {
                    g_dht20_ok = 0U;
                    s_state    = DHT20_STATE_IDLE;
                }
                break;
            }

            /* Verify CRC-8 over bytes 0..5 against byte 6 */
            if (dht20_crc8(buf, 6U) == buf[6]) {
                uint32_t hum_raw = ((uint32_t)buf[1] << 12)
                                 | ((uint32_t)buf[2] << 4)
                                 | ((uint32_t)buf[3] >> 4);

                uint32_t temp_raw = (((uint32_t)buf[3] & 0x0FU) << 16)
                                  | ((uint32_t)buf[4] << 8)
                                  | (uint32_t)buf[5];

                g_humidity_pct  = ((float)hum_raw / 1048576.0f) * 100.0f;
                g_temperature_c = ((float)temp_raw / 1048576.0f) * 200.0f - 50.0f;
                g_dht20_ok      = 1U;
            } else {
                g_dht20_ok = 0U;
            }

            s_state = DHT20_STATE_IDLE;
        }
        break;

    default:
        s_state      = DHT20_STATE_IDLE;
        s_idle_ticks = 0U;
        break;
    }
}
