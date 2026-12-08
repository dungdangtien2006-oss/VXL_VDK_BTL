#include "dht20.h"

#define DHT20_I2C_TIMEOUT_MS   50U
#define DHT20_BUSY_MASK        0x80U
#define DHT20_CAL_READY_MASK   0x18U
#define DHT20_SCALE_20BIT      1048576.0f

typedef enum {
    DHT20_STAGE_TRIGGER = 0,
    DHT20_STAGE_READ    = 1
} Dht20Stage_t;

static I2C_HandleTypeDef *g_dht_bus = NULL;
static Dht20Stage_t       g_stage   = DHT20_STAGE_TRIGGER;
static Dht20Reading_t     g_reading = { 0.0f, 0.0f, 0U };

static void reset_cal_register(uint8_t reg) {
    uint8_t cmd[3] = { reg, 0x00U, 0x00U };
    uint8_t rx[3]  = { 0U };
    if (HAL_I2C_Master_Transmit(g_dht_bus, DHT20_I2C_ADDR_8BIT, cmd, 3U, DHT20_I2C_TIMEOUT_MS) != HAL_OK) {
        return;
    }
    HAL_Delay(5);
    if (HAL_I2C_Master_Receive(g_dht_bus, DHT20_I2C_ADDR_8BIT, rx, 3U, DHT20_I2C_TIMEOUT_MS) != HAL_OK) {
        return;
    }
    HAL_Delay(10);
    uint8_t restore[3] = { (uint8_t)(0xB0U | reg), rx[1], rx[2] };
    HAL_I2C_Master_Transmit(g_dht_bus, DHT20_I2C_ADDR_8BIT, restore, 3U, DHT20_I2C_TIMEOUT_MS);
}

static void ensure_sensor_calibrated(void) {
    uint8_t status_cmd = 0x71U;
    uint8_t status_val = 0U;

    if (HAL_I2C_Master_Transmit(g_dht_bus, DHT20_I2C_ADDR_8BIT, &status_cmd, 1U, DHT20_I2C_TIMEOUT_MS) != HAL_OK) {
        return;
    }
    if (HAL_I2C_Master_Receive(g_dht_bus, DHT20_I2C_ADDR_8BIT, &status_val, 1U, DHT20_I2C_TIMEOUT_MS) != HAL_OK) {
        return;
    }

    if ((status_val & DHT20_CAL_READY_MASK) != DHT20_CAL_READY_MASK) {
        reset_cal_register(0x1BU);
        reset_cal_register(0x1CU);
        reset_cal_register(0x1EU);
        HAL_Delay(10);
    }
}

static void decode_measurement(const uint8_t frame[7]) {
    if ((frame[0] & DHT20_BUSY_MASK) != 0U) {
        return;
    }

    uint32_t raw_h = ((uint32_t)frame[1] << 12)
                   | ((uint32_t)frame[2] << 4)
                   | ((uint32_t)frame[3] >> 4);

    uint32_t raw_t = (((uint32_t)frame[3] & 0x0FU) << 16)
                   | ((uint32_t)frame[4] << 8)
                   | ((uint32_t)frame[5]);

    g_reading.humidity_rh   = ((float)raw_h * 100.0f) / DHT20_SCALE_20BIT;
    g_reading.temperature_c = (((float)raw_t * 200.0f) / DHT20_SCALE_20BIT) - 50.0f;
    g_reading.valid         = 1U;
}

void dht20_driver_init(I2C_HandleTypeDef *bus) {
    g_dht_bus               = bus;
    g_stage                 = DHT20_STAGE_TRIGGER;
    g_reading.temperature_c = 0.0f;
    g_reading.humidity_rh   = 0.0f;
    g_reading.valid         = 0U;

    if (g_dht_bus != NULL) {
        HAL_Delay(100);
        ensure_sensor_calibrated();
    }
}

void dht20_poll_task(void) {
    if (g_dht_bus == NULL) {
        return;
    }

    if (g_stage == DHT20_STAGE_TRIGGER) {
        uint8_t trig_cmd[3] = { 0xACU, 0x33U, 0x00U };
        if (HAL_I2C_Master_Transmit(g_dht_bus, DHT20_I2C_ADDR_8BIT, trig_cmd, 3U, DHT20_I2C_TIMEOUT_MS) == HAL_OK) {
            g_stage = DHT20_STAGE_READ;
        }
    } else {
        uint8_t rx_buf[7] = { 0U };
        if (HAL_I2C_Master_Receive(g_dht_bus, DHT20_I2C_ADDR_8BIT, rx_buf, 7U, DHT20_I2C_TIMEOUT_MS) == HAL_OK) {
            decode_measurement(rx_buf);
        }
        g_stage = DHT20_STAGE_TRIGGER;
    }
}

float dht20_get_temperature(void) {
    return g_reading.temperature_c;
}

float dht20_get_humidity(void) {
    return g_reading.humidity_rh;
}
