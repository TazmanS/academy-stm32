#include "stm32f4xx_hal.h"
#include "app/app.h"

int main(void)
{
  HAL_Init();

  setup();

  while (1)
  {
    loop();
  }
}

void SysTick_Handler(void)
{
  HAL_IncTick();
}
