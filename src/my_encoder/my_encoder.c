#include "my_encoder.h"

#include "stm32f3xx_hal.h"
#include "configs/pins/pins.h"

#define ENCODER_COUNTS_PER_DETENT 4

static TIM_HandleTypeDef htim2;
static uint16_t prev_count;
static int16_t encoder_accumulator;
static int32_t counter;

static void encoder_gpio_init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  __HAL_RCC_GPIOA_CLK_ENABLE();

  GPIO_InitStruct.Pin = ENCODER_CH1_PIN | ENCODER_CH2_PIN;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  GPIO_InitStruct.Alternate = GPIO_AF1_TIM2;
  HAL_GPIO_Init(ENCODER_PORT, &GPIO_InitStruct);
}

static void encoder_tim2_init(void)
{
  TIM_Encoder_InitTypeDef sConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  __HAL_RCC_TIM2_CLK_ENABLE();

  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 0;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 65535;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;

  sConfig.EncoderMode = TIM_ENCODERMODE_TI12;

  sConfig.IC1Polarity = TIM_ICPOLARITY_RISING;
  sConfig.IC1Selection = TIM_ICSELECTION_DIRECTTI;
  sConfig.IC1Prescaler = TIM_ICPSC_DIV1;
  sConfig.IC1Filter = 5;

  sConfig.IC2Polarity = TIM_ICPOLARITY_RISING;
  sConfig.IC2Selection = TIM_ICSELECTION_DIRECTTI;
  sConfig.IC2Prescaler = TIM_ICPSC_DIV1;
  sConfig.IC2Filter = 5;

  HAL_TIM_Encoder_Init(&htim2, &sConfig);

  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig);
}

void init_encoder(void)
{
  encoder_gpio_init();
  encoder_tim2_init();

  HAL_TIM_Encoder_Start(&htim2, TIM_CHANNEL_ALL);

  prev_count = (uint16_t)__HAL_TIM_GET_COUNTER(&htim2);
  encoder_accumulator = 0;
  counter = 0;
}

bool encoder_update(void)
{
  uint16_t curr_count = (uint16_t)__HAL_TIM_GET_COUNTER(&htim2);
  int16_t delta = (int16_t)(curr_count - prev_count);
  bool changed = false;

  if (delta != 0)
  {
    encoder_accumulator += delta;

    while (encoder_accumulator >= ENCODER_COUNTS_PER_DETENT)
    {
      counter += 1;
      encoder_accumulator -= ENCODER_COUNTS_PER_DETENT;
      changed = true;
    }

    while (encoder_accumulator <= -ENCODER_COUNTS_PER_DETENT)
    {
      counter -= 1;
      encoder_accumulator += ENCODER_COUNTS_PER_DETENT;
      changed = true;
    }

    prev_count = curr_count;
  }

  return changed;
}

int32_t encoder_get_counter(void)
{
  return counter;
}
