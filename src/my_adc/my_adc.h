#ifndef MY_ADC_h
#define MY_ADC_h

#include "stdint.h"
#include "stm32f3xx_hal.h"

extern ADC_HandleTypeDef motor_adc;

uint16_t read_potentiometer(ADC_HandleTypeDef *hadc);

void init_my_adc();

#endif