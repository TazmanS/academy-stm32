#include "stm32f3xx_hal.h"
#include <string.h>
#include <stdio.h>

/* ===================== CONFIG ===================== */
#define UART_BAUDRATE 115200
#define RX_BUF_SIZE 32

#define LED_PORT GPIOA
#define LED_PIN GPIO_PIN_5

/* ===================== HANDLES ==================== */
UART_HandleTypeDef huart1; // ESP32
UART_HandleTypeDef huart2; // ST-Link VCP (logs)

/* ===================== RX STATE =================== */
static uint8_t rx_byte;
static char rx_buf[RX_BUF_SIZE];
static uint8_t rx_idx = 0;

/* ===================== PROTOTYPES ================= */
static void GPIO_Init(void);
static void UART1_Init(void);
static void UART2_Init(void);
static void Error_Handler(void);
static void send_to_esp32(const char *msg);

/* ===================== COMMAND ==================== */
static void process_command(const char *cmd)
{
  if (strcmp(cmd, "TOGGLE") == 0)
  {
    HAL_GPIO_TogglePin(LED_PORT, LED_PIN);
    send_to_esp32("TOGGLE\r\n");
    printf("GET DATA FROM ESP32: %s\r\n", cmd);
    printf("SEND DATA TO ESP32: %s\r\n", cmd);
  }
}

/* ===================== MAIN ======================= */
int main(void)
{
  HAL_Init();

  GPIO_Init();
  UART2_Init(); // UART for logs

  UART1_Init(); // UART for ESP32 communication

  HAL_UART_Receive_IT(&huart1, &rx_byte, 1);

  while (1)
  {
  }
}

/* ===================== SEND MESSAGE TO ESP32 ============== */
static void send_to_esp32(const char *msg)
{
  HAL_UART_Transmit(&huart1, (uint8_t *)msg, strlen(msg), HAL_MAX_DELAY);
}

/* ===================== UART CALLBACK ============== */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART1)
  {
    if (rx_byte == '\n')
    {
      rx_buf[rx_idx] = '\0';
      process_command(rx_buf);
      rx_idx = 0;
    }
    else
    {
      if (rx_idx < RX_BUF_SIZE - 1)
        rx_buf[rx_idx++] = rx_byte;
      else
        rx_idx = 0;
    }

    HAL_UART_Receive_IT(&huart1, &rx_byte, 1);
  }
}

/* ===================== IRQ HANDLER ================ */
void USART1_IRQHandler(void)
{
  HAL_UART_IRQHandler(&huart1);
}

/* ===================== GPIO INIT ================== */
static void GPIO_Init(void)
{
  __HAL_RCC_GPIOA_CLK_ENABLE();

  GPIO_InitTypeDef gpio = {0};

  /* LED */
  gpio.Pin = LED_PIN;
  gpio.Mode = GPIO_MODE_OUTPUT_PP;
  gpio.Pull = GPIO_NOPULL;
  gpio.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LED_PORT, &gpio);

  HAL_GPIO_WritePin(LED_PORT, LED_PIN, GPIO_PIN_RESET);

  /* USART1 PA9 PA10 (ESP32) */
  gpio.Pin = GPIO_PIN_9 | GPIO_PIN_10;
  gpio.Mode = GPIO_MODE_AF_PP;
  gpio.Pull = GPIO_PULLUP;
  gpio.Speed = GPIO_SPEED_FREQ_HIGH;
  gpio.Alternate = GPIO_AF7_USART1;
  HAL_GPIO_Init(GPIOA, &gpio);

  /* USART2 PA2 PA3 */
  gpio.Pin = GPIO_PIN_2 | GPIO_PIN_3;
  gpio.Alternate = GPIO_AF7_USART2;
  HAL_GPIO_Init(GPIOA, &gpio);
}

/* ===================== UART1 (ESP32) ============== */
static void UART1_Init(void)
{
  __HAL_RCC_USART1_CLK_ENABLE();

  huart1.Instance = USART1;
  huart1.Init.BaudRate = UART_BAUDRATE;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;

  if (HAL_UART_Init(&huart1) != HAL_OK)
    Error_Handler();

  HAL_NVIC_SetPriority(USART1_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(USART1_IRQn);
}

/* ===================== UART2 (LOGS) =============== */
static void UART2_Init(void)
{
  __HAL_RCC_USART2_CLK_ENABLE();

  huart2.Instance = USART2;
  huart2.Init.BaudRate = UART_BAUDRATE;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;

  if (HAL_UART_Init(&huart2) != HAL_OK)
    Error_Handler();
}

/* ===================== printf redirect ============ */
int _write(int file, char *ptr, int len)
{
  HAL_UART_Transmit(&huart2, (uint8_t *)ptr, len, HAL_MAX_DELAY);
  return len;
}

/* ===================== ERROR ====================== */
static void Error_Handler(void)
{
  __disable_irq();
  while (1)
  {
  }
}

/*===================== SYSTICK HANDLER ===================== */
void SysTick_Handler(void)
{
  HAL_IncTick();
}