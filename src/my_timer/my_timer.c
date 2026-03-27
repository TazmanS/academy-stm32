#include "my_timer.h"
#include "stm32f3xx_hal.h"

#define PIN_MOTOR_PWM GPIO_PIN_5

TIM_HandleTypeDef htim2;

static uint32_t get_tim2_clock_hz(void)
{
  RCC_ClkInitTypeDef clk_init;
  uint32_t flash_latency;
  uint32_t pclk1 = HAL_RCC_GetPCLK1Freq();

  HAL_RCC_GetClockConfig(&clk_init, &flash_latency);

  if (clk_init.APB1CLKDivider == RCC_HCLK_DIV1)
  {
    return pclk1;
  }

  return pclk1 * 2U;
}

static void init_tim2_gpio(void)
{
  GPIO_InitTypeDef GPIO_InitStruct;

  __HAL_RCC_GPIOA_CLK_ENABLE();

  GPIO_InitStruct.Pin = PIN_MOTOR_PWM;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  GPIO_InitStruct.Alternate = GPIO_AF1_TIM2;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}

void init_tim2(void)
{
  uint32_t tim_clk_hz;
  uint32_t timer_tick_hz;

  __HAL_RCC_TIM2_CLK_ENABLE();
  init_tim2_gpio();

  tim_clk_hz = get_tim2_clock_hz();
  timer_tick_hz = 1000000U;

  htim2.Instance = TIM2;
  htim2.Init.Prescaler = (tim_clk_hz / timer_tick_hz) - 1U;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 20000 - 1;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;

  HAL_TIM_PWM_Init(&htim2);

  TIM_OC_InitTypeDef sConfigOC = {0};
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;

  HAL_TIM_PWM_ConfigChannel(&htim2, &sConfigOC, TIM_CHANNEL_1);
}

void init_my_timer(void)
{
  init_tim2();
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);
}