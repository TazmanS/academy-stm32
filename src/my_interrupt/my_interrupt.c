#include "my_interrupt.h"
#include "stm32f3xx_hal.h"
#include "stdio.h"

#include "my_buzzer/my_buzzer.h"

#define BUTTON_C_INTERRUPT_PIN GPIO_PIN_5
#define BUTTON_D_INTERRUPT_PIN GPIO_PIN_6
#define BUTTON_E_INTERRUPT_PIN GPIO_PIN_7

#define BUTTON_INTERRUPT_PORT GPIOA
#define DEBOUNCE_DELAY_MS 200

typedef struct
{
  uint16_t pin;
  GPIO_TypeDef *port;
  uint32_t last_interrupt_time;
} button_interrupt_t;

button_interrupt_t button_c_interrupt = {BUTTON_C_INTERRUPT_PIN, BUTTON_INTERRUPT_PORT, 0};
button_interrupt_t button_d_interrupt = {BUTTON_D_INTERRUPT_PIN, BUTTON_INTERRUPT_PORT, 0};
button_interrupt_t button_e_interrupt = {BUTTON_E_INTERRUPT_PIN, BUTTON_INTERRUPT_PORT, 0};

static buzzer_state_t get_active_buzzer_note(void)
{
  if (HAL_GPIO_ReadPin(button_c_interrupt.port, button_c_interrupt.pin) == GPIO_PIN_RESET)
    return BUZZER_C;

  if (HAL_GPIO_ReadPin(button_d_interrupt.port, button_d_interrupt.pin) == GPIO_PIN_RESET)
    return BUZZER_D;

  if (HAL_GPIO_ReadPin(button_e_interrupt.port, button_e_interrupt.pin) == GPIO_PIN_RESET)
    return BUZZER_E;

  return BUZZER_OFF;
}

void EXTI9_5_IRQHandler(void)
{
  if (__HAL_GPIO_EXTI_GET_IT(GPIO_PIN_5))
    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_5);

  if (__HAL_GPIO_EXTI_GET_IT(GPIO_PIN_6))
    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_6);

  if (__HAL_GPIO_EXTI_GET_IT(GPIO_PIN_7))
    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_7);
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
  uint32_t get_tick = HAL_GetTick();
  buzzer_state_t active_note;

  if (GPIO_Pin == button_c_interrupt.pin)
  {
    if (HAL_GPIO_ReadPin(button_c_interrupt.port, button_c_interrupt.pin) == GPIO_PIN_RESET &&
        (get_tick - button_c_interrupt.last_interrupt_time > DEBOUNCE_DELAY_MS))
    {
      button_c_interrupt.last_interrupt_time = get_tick;
      // printf("Button C is pressed\r\n");
    }
  }
  else if (GPIO_Pin == button_d_interrupt.pin)
  {
    if (HAL_GPIO_ReadPin(button_d_interrupt.port, button_d_interrupt.pin) == GPIO_PIN_RESET &&
        (get_tick - button_d_interrupt.last_interrupt_time > DEBOUNCE_DELAY_MS))
    {
      button_d_interrupt.last_interrupt_time = get_tick;
      // printf("Button D is pressed\r\n");
    }
  }
  else if (GPIO_Pin == button_e_interrupt.pin)
  {
    if (HAL_GPIO_ReadPin(button_e_interrupt.port, button_e_interrupt.pin) == GPIO_PIN_RESET &&
        (get_tick - button_e_interrupt.last_interrupt_time > DEBOUNCE_DELAY_MS))
    {
      button_e_interrupt.last_interrupt_time = get_tick;
      // printf("Button E is pressed\r\n");
    }
  }

  active_note = get_active_buzzer_note();
  set_buzzer_state(active_note);
}

void init_button_interrupt(button_interrupt_t *button_interrupt, IRQn_Type irq)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  GPIO_InitStruct.Pin = button_interrupt->pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING_FALLING;
  GPIO_InitStruct.Pull = GPIO_PULLUP;

  HAL_GPIO_Init(button_interrupt->port, &GPIO_InitStruct);

  HAL_NVIC_SetPriority(irq, 0, 0);
  HAL_NVIC_EnableIRQ(irq);
}

void init_my_interrupt(void)
{
  init_button_interrupt(&button_c_interrupt, EXTI9_5_IRQn);
  init_button_interrupt(&button_d_interrupt, EXTI9_5_IRQn);
  init_button_interrupt(&button_e_interrupt, EXTI9_5_IRQn);
}