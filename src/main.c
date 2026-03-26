#include "stm32f3xx_hal.h"
#include "stdio.h"

#include "my_uart/my_uart.h"
#include "my_interrupt/my_interrupt.h"
#include "my_timer/my_timer.h"
#include "my_buzzer/my_buzzer.h"

int main(void)
{
  HAL_Init();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  init_uart2();

  init_my_interrupt();
  init_my_timer();
  init_my_buzzer();

  printf("UART is READY\r\n");

  while (1)
  {

    HAL_Delay(1000);
  }
}

void SysTick_Handler(void)
{
  HAL_IncTick();
}
