#ifndef MY_TIMER_H
#define MY_TIMER_H

#include "stm32f3xx_hal.h"

extern TIM_HandleTypeDef htim2;
extern TIM_HandleTypeDef htim3;

void init_my_timer(void);

#endif