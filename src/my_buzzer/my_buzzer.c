#include "my_buzzer.h"
#include "stm32f3xx_hal.h"
#include "my_timer/my_timer.h"

#define BUZZER_PIN GPIO_PIN_0
#define BUZZER_PORT GPIOA

void init_my_buzzer(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  GPIO_InitStruct.Pin = BUZZER_PIN;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  GPIO_InitStruct.Alternate = GPIO_AF1_TIM2;

  HAL_GPIO_Init(BUZZER_PORT, &GPIO_InitStruct);
}

void set_buzzer_state(buzzer_state_t state)
{
  uint32_t period = 0;
  uint32_t pulse = 0;

  switch (state)
  {
  case BUZZER_C:
    // period = 3822 - 1; // ~261 Hz (C4)
    period = 100 - 1; // for testing
    break;
  case BUZZER_D:
    // period = 3401 - 1; // ~294 Hz (D4)
    period = 2000 - 1; // for testing
    break;
  case BUZZER_E:
    // period = 3030 - 1; // ~330 Hz (E4)
    period = 4000 - 1; // for testing
    break;
  case BUZZER_OFF:
    period = 0;
    break;
  }

  if (period == 0)
  {
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, 0);
    return;
  }

  pulse = period / 2;
  __HAL_TIM_SET_AUTORELOAD(&htim2, period);
  __HAL_TIM_SET_COUNTER(&htim2, 0);

  __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, pulse);
}