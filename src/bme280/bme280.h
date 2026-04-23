#ifndef BME280_H
#define BME280_H

#include <stdbool.h>

bool bme280_init(void);
bool bme280_read(float *temperature_c, float *humidity_rh, float *pressure_hpa);

#endif
