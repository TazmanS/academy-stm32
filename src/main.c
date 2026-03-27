#include "stm32f3xx_hal.h"
#include "stdio.h"

#include "my_uart/my_uart.h"
#include "my_adc/my_adc.h"
#include "my_timer/my_timer.h"

#define ADC_MAX_VALUE 4095U
#define SERVO_MIN_PULSE_US 1000U
#define SERVO_MAX_PULSE_US 2000U
#define POT_ANGLE_RANGE_DEG 270U   /* typical potentiometer full sweep */
#define SERVO_ANGLE_RANGE_DEG 180U /* typical servo full sweep */
#define COMMON_ANGLE_RANGE_DEG (SERVO_ANGLE_RANGE_DEG < POT_ANGLE_RANGE_DEG \
                                    ? SERVO_ANGLE_RANGE_DEG                 \
                                    : POT_ANGLE_RANGE_DEG)

int main(void)
{
  HAL_Init();

  __HAL_RCC_GPIOA_CLK_ENABLE();

  init_uart2();
  init_my_adc();
  init_my_timer();

  printf("UART is ready\n");

  while (1)
  {
    uint16_t pot_value = read_potentiometer(&motor_adc);

    /* Convert ADC to potentiometer angle, then clip to the common range */
    uint32_t angle_deg = (uint32_t)pot_value * POT_ANGLE_RANGE_DEG / ADC_MAX_VALUE;
    if (angle_deg > COMMON_ANGLE_RANGE_DEG)
    {
      angle_deg = COMMON_ANGLE_RANGE_DEG;
    }

    /* Map angle 1:1 to servo pulse width */
    uint16_t motor_pwm = SERVO_MIN_PULSE_US +
                         (uint16_t)(angle_deg *
                                    (SERVO_MAX_PULSE_US - SERVO_MIN_PULSE_US) /
                                    COMMON_ANGLE_RANGE_DEG);

    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, motor_pwm);

    printf("Angle from left: %lu deg, PWM: %u us\n", (unsigned long)angle_deg, pot_value);

    HAL_Delay(1000);
  }
}

void SysTick_Handler(void)
{
  HAL_IncTick();
}
