#include "logger.h"
#include "stm32f3xx_hal.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

static UART_HandleTypeDef huart2;
static bool logger_ready = false;

static void usart2_init(void)
{
  GPIO_InitTypeDef gpio_init = {0};

  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_USART2_CLK_ENABLE();

  gpio_init.Pin = GPIO_PIN_2 | GPIO_PIN_3;
  gpio_init.Mode = GPIO_MODE_AF_PP;
  gpio_init.Pull = GPIO_NOPULL;
  gpio_init.Speed = GPIO_SPEED_FREQ_HIGH;
  gpio_init.Alternate = GPIO_AF7_USART2;
  HAL_GPIO_Init(GPIOA, &gpio_init);

  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  HAL_UART_Init(&huart2);
}

bool logger_init(void)
{
  usart2_init();
  logger_ready = true;
  return true;
}

void logger_logf(const char *format, ...)
{
  char message[192];
  size_t length;
  va_list args;

  if (!logger_ready || format == 0)
    return;

  va_start(args, format);
  vsnprintf(message, sizeof(message), format, args);
  va_end(args);

  length = strlen(message);

  if (length > (sizeof(message) - 3))
    length = sizeof(message) - 3;

  message[length++] = '\r';
  message[length++] = '\n';
  message[length] = '\0';

  HAL_UART_Transmit(&huart2, (uint8_t *)message, (uint16_t)length, 100);
}
