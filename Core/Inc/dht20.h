#ifndef INC_DHT20_H_
#define INC_DHT20_H_

#include "main.h"
#include <stdint.h>

#define DHT20_I2C_ADDR_7BIT  0x38U
#define DHT20_I2C_ADDR_8BIT  (DHT20_I2C_ADDR_7BIT << 1)

typedef struct {
    float   temperature_c;
    float   humidity_rh;
    uint8_t valid;
} Dht20Reading_t;

void  dht20_driver_init(I2C_HandleTypeDef *bus);
void  dht20_poll_task(void);
float dht20_get_temperature(void);
float dht20_get_humidity(void);

#endif /* INC_DHT20_H_ */
