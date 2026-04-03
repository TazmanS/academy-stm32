#include "my_buzzer.h"

#include "stm32f3xx_hal.h"
#include "configs/pins/pins.h"

#define BUZZER_TIMER_FREQ_HZ 1000000U

static TIM_HandleTypeDef htim4;
static uint8_t buzzer_volume_percent = 70;

static uint32_t clamp_u32(uint32_t v, uint32_t min_v, uint32_t max_v)
{
  if (v < min_v)
    return min_v;
  if (v > max_v)
    return max_v;
  return v;
}

static void buzzer_pwm_pin_init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  __HAL_RCC_GPIOB_CLK_ENABLE();

  GPIO_InitStruct.Pin = BUZZER_PIN;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  GPIO_InitStruct.Alternate = GPIO_AF2_TIM4;
  HAL_GPIO_Init(BUZZER_PORT, &GPIO_InitStruct);
}

static void buzzer_timer_init(void)
{
  TIM_OC_InitTypeDef sConfigOC = {0};

  __HAL_RCC_TIM4_CLK_ENABLE();

  htim4.Instance = TIM4;
  htim4.Init.Prescaler = 71;
  htim4.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim4.Init.Period = 999;
  htim4.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim4.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  HAL_TIM_PWM_Init(&htim4);

  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  HAL_TIM_PWM_ConfigChannel(&htim4, &sConfigOC, TIM_CHANNEL_1);
}

static void buzzer_play_tone(uint32_t freq_hz, uint32_t on_ms, uint32_t off_ms)
{
  uint32_t safe_freq = clamp_u32(freq_hz, 100U, 10000U);
  uint32_t period = (BUZZER_TIMER_FREQ_HZ / safe_freq) - 1U;
  uint32_t pulse = ((period + 1U) * buzzer_volume_percent) / 100U;

  __HAL_TIM_SET_AUTORELOAD(&htim4, period);
  __HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_1, pulse);
  __HAL_TIM_SET_COUNTER(&htim4, 0U);

  HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_1);
  HAL_Delay(on_ms);
  HAL_TIM_PWM_Stop(&htim4, TIM_CHANNEL_1);

  if (off_ms > 0)
    HAL_Delay(off_ms);
}

void init_buzzer(void)
{
  buzzer_pwm_pin_init();
  buzzer_timer_init();
}

void buzzer_set_volume(uint8_t volume_percent)
{
  if (volume_percent > 100U)
    volume_percent = 100U;

  buzzer_volume_percent = volume_percent;
}

void buzzer_success_signal(void)
{
  buzzer_play_tone(2600, 70, 50);
  buzzer_play_tone(3200, 90, 0);
}

void buzzer_error_signal(void)
{
  buzzer_play_tone(700, 250, 40);
  buzzer_play_tone(500, 220, 0);
}
