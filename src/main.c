#include "stm32f3xx_hal.h"
#include "stdio.h"

#include "my_uart/my_uart.h"
#include "my_adc/my_adc.h"
#include "my_timer/my_timer.h"

#define PIN_LED_PWM GPIO_PIN_5
#define PIN_MOTOR_PWM GPIO_PIN_6

void init_pwm_pins(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  GPIO_InitStruct.Pin = PIN_LED_PWM;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  GPIO_InitStruct.Alternate = GPIO_AF1_TIM2;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = PIN_MOTOR_PWM;
  GPIO_InitStruct.Alternate = GPIO_AF2_TIM3;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}

int main(void)
{
  HAL_Init();

  __HAL_RCC_GPIOA_CLK_ENABLE();

  init_pwm_pins();
  init_my_timer();

  init_my_adc();
  init_uart2();

  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);
  HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);

  printf("UART is ready\r\n");

  while (1)
  {
    uint16_t led_value = readPotentiometer(&led_adc);
    uint16_t led_pwm = led_value * (htim2.Init.Period + 1) / 4095;

    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, led_pwm);

    printf("LED Value: %u, PWM: %u\r\n", led_value, led_pwm);

    uint16_t motor_value = readPotentiometer(&motor_adc);
    uint16_t motor_pwm = motor_value * (htim3.Init.Period + 1) / 4095;

    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, motor_pwm);

    printf("MOTOR Value: %u, PWM: %u\r\n", motor_value, motor_pwm);

    HAL_Delay(5000);
  }
}

void SysTick_Handler(void)
{
  HAL_IncTick();
}
