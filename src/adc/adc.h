#ifndef ADC_H
#define ADC_H

#include "stm32f3xx_hal.h"

#define ADC_BUF_SIZE 64

extern uint16_t adc_buf[ADC_BUF_SIZE];
extern volatile uint8_t adc_half_ready;
extern volatile uint8_t adc_full_ready;

void ADC_Init(void);
void ADC_Start(void);

#endif
