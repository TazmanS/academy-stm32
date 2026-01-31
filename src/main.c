#include "stm32f4xx_hal.h"
#include <stdbool.h>

#define LED_PIN GPIO_PIN_13
#define LED_GPIO_PORT GPIOC

#define BUTTON_PIN GPIO_PIN_4
#define BUTTON_GPIO_PORT GPIOA

volatile bool led_state = false;
#define DEBAUNCE_DELAY 200

void EXTI4_IRQHandler(void)
{
  HAL_GPIO_EXTI_IRQHandler(BUTTON_PIN);
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
  static uint32_t last_interrupt_time = 0;
  uint32_t current_time = HAL_GetTick();
  if (GPIO_Pin == BUTTON_PIN)
  {
    if ((current_time - last_interrupt_time) > DEBAUNCE_DELAY)
    {
      led_state = !led_state;
      last_interrupt_time = current_time;
    }
  }
}

int main(void)
{
  HAL_Init();

  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  GPIO_InitTypeDef GPIO_PIN_InitStruct;

  GPIO_PIN_InitStruct.Pin = LED_PIN;
  GPIO_PIN_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_PIN_InitStruct.Pull = GPIO_PULLUP;
  GPIO_PIN_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(LED_GPIO_PORT, &GPIO_PIN_InitStruct);

  GPIO_InitTypeDef GPIO_BUTTON_InitStruct;
  GPIO_BUTTON_InitStruct.Pin = BUTTON_PIN;
  GPIO_BUTTON_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_BUTTON_InitStruct.Pull = GPIO_PULLUP;

  HAL_GPIO_Init(BUTTON_GPIO_PORT, &GPIO_BUTTON_InitStruct);
  HAL_NVIC_SetPriority(EXTI4_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI4_IRQn);

  while (1)
  {
    HAL_GPIO_WritePin(LED_GPIO_PORT, LED_PIN, led_state ? GPIO_PIN_SET : GPIO_PIN_RESET);

    HAL_Delay(10);
  }
}

void SysTick_Handler(void)
{
  HAL_IncTick();
}
