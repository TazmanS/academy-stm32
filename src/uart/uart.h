#ifndef UART_H
#define UART_H

#include "stm32f3xx_hal.h"

void UART_Init(void);
void UART_SendValue(uint16_t value);

#endif
