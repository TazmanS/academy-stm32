#include "my_adc.h"
#include "stm32f3xx_hal.h"

#define PIN_LED_POT GPIO_PIN_0
#define PIN_MOTOR_POT GPIO_PIN_1

ADC_HandleTypeDef led_adc;
ADC_HandleTypeDef motor_adc;

static void configure_adc_channel(ADC_HandleTypeDef *adc, uint32_t channel)
{
  ADC_ChannelConfTypeDef sConfig = {0};

  sConfig.Channel = channel;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_601CYCLES_5;
  sConfig.SingleDiff = ADC_SINGLE_ENDED;
  sConfig.OffsetNumber = ADC_OFFSET_NONE;
  sConfig.Offset = 0;

  HAL_ADC_ConfigChannel(adc, &sConfig);
}

static void init_adc(ADC_HandleTypeDef *adc, uint32_t channel)
{
  __HAL_RCC_ADC12_CLK_ENABLE();

  adc->Instance = ADC1;
  adc->Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
  adc->Init.Resolution = ADC_RESOLUTION_12B;
  adc->Init.DataAlign = ADC_DATAALIGN_RIGHT;
  adc->Init.ScanConvMode = ADC_SCAN_DISABLE;
  adc->Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  adc->Init.LowPowerAutoWait = DISABLE;
  adc->Init.ContinuousConvMode = DISABLE;
  adc->Init.NbrOfConversion = 1;
  adc->Init.DiscontinuousConvMode = DISABLE;
  adc->Init.ExternalTrigConv = ADC_SOFTWARE_START;
  adc->Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  adc->Init.DMAContinuousRequests = DISABLE;

  HAL_ADC_Init(adc);

  HAL_ADCEx_Calibration_Start(adc, ADC_SINGLE_ENDED);
  HAL_Delay(10);

  configure_adc_channel(adc, channel);
}

void init_adc_gpio(uint16_t pin)
{
  GPIO_InitTypeDef GPIO_InitStruct;

  GPIO_InitStruct.Pin = pin;
  GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}

uint16_t readPotentiometer(ADC_HandleTypeDef *hadc)
{
  uint16_t value = 0;

  if (hadc == &led_adc)
  {
    configure_adc_channel(hadc, ADC_CHANNEL_1);
  }
  else if (hadc == &motor_adc)
  {
    configure_adc_channel(hadc, ADC_CHANNEL_2);
  }

  if (HAL_ADC_Start(hadc) != HAL_OK)
  {
    return 0;
  }

  if (HAL_ADC_PollForConversion(hadc, 50) == HAL_OK)
  {
    value = HAL_ADC_GetValue(hadc);
  }

  HAL_ADC_Stop(hadc);

  return value;
}

void init_my_adc()
{
  init_adc_gpio(PIN_LED_POT);
  init_adc_gpio(PIN_MOTOR_POT);

  init_adc(&led_adc, ADC_CHANNEL_1);
  init_adc(&motor_adc, ADC_CHANNEL_2);
}