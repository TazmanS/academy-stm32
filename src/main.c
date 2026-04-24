#include "stm32f3xx_hal.h"
#include "adc/adc.h"
#include "uart/uart.h"

static void SystemClock_Config(void);
static uint16_t calc_average(uint16_t *buf, uint16_t len);

int main(void)
{
  HAL_Init();
  SystemClock_Config();

  ADC_Init();
  UART_Init();
  ADC_Start();

  uint16_t latest_adc_value = 0;
  uint8_t have_value = 0;
  uint32_t next_log_ms = HAL_GetTick() + 1000;

  while (1)
  {
    if (adc_half_ready)
    {
      adc_half_ready = 0;
      latest_adc_value = calc_average(&adc_buf[0], ADC_BUF_SIZE / 2);
      have_value = 1;
    }

    if (adc_full_ready)
    {
      adc_full_ready = 0;
      latest_adc_value = calc_average(&adc_buf[ADC_BUF_SIZE / 2], ADC_BUF_SIZE / 2);
      have_value = 1;
    }

    if (have_value && HAL_GetTick() >= next_log_ms)
    {
      UART_SendValue(latest_adc_value);
      next_log_ms += 1000;
    }
  }
}

static uint16_t calc_average(uint16_t *buf, uint16_t len)
{
  uint32_t sum = 0;
  for (uint16_t i = 0; i < len; i++)
    sum += buf[i];
  return (uint16_t)(sum / len);
}

static void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  HAL_RCC_OscConfig(&RCC_OscInitStruct);

  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK |
                                RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;
  HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0);
}

void SysTick_Handler(void) { HAL_IncTick(); }