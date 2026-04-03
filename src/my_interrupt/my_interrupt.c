#include "my_interrupt.h"
#include "stm32f3xx_hal.h"
#include "stdio.h"
#include "configs/pins/pins.h"

#define DEBOUNCE_DELAY_MS 200

typedef struct
{
  uint16_t pin;
  GPIO_TypeDef *port;
  uint32_t last_interrupt_time;
} button_interrupt_t;

button_interrupt_t button_left_interrupt;
button_interrupt_t button_right_interrupt;
button_interrupt_t button_enter_interrupt;

static volatile bool left_pressed_event = false;
static volatile bool right_pressed_event = false;
static volatile bool enter_pressed_event = false;

void EXTI9_5_IRQHandler(void)
{
  if (__HAL_GPIO_EXTI_GET_IT(BUTTON_LEFT_PIN))
    HAL_GPIO_EXTI_IRQHandler(BUTTON_LEFT_PIN);

  if (__HAL_GPIO_EXTI_GET_IT(BUTTON_RIGHT_PIN))
    HAL_GPIO_EXTI_IRQHandler(BUTTON_RIGHT_PIN);

  if (__HAL_GPIO_EXTI_GET_IT(BUTTON_ENTER_PIN))
    HAL_GPIO_EXTI_IRQHandler(BUTTON_ENTER_PIN);
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
  uint32_t get_tick = HAL_GetTick();

  if (GPIO_Pin == button_left_interrupt.pin)
  {
    if (get_tick - button_left_interrupt.last_interrupt_time > DEBOUNCE_DELAY_MS)
    {
      printf("Button LEFT interrupt at time %lu ms\n", get_tick);

      button_left_interrupt.last_interrupt_time = get_tick;
      left_pressed_event = true;
    }
  }
  else if (GPIO_Pin == button_right_interrupt.pin)
  {
    if (get_tick - button_right_interrupt.last_interrupt_time > DEBOUNCE_DELAY_MS)
    {
      printf("Button RIGHT interrupt at time %lu ms\n", get_tick);

      button_right_interrupt.last_interrupt_time = get_tick;
      right_pressed_event = true;
    }
  }
  else if (GPIO_Pin == button_enter_interrupt.pin)
  {
    if (get_tick - button_enter_interrupt.last_interrupt_time > DEBOUNCE_DELAY_MS)
    {
      printf("Button ENTER interrupt at time %lu ms\n", get_tick);

      button_enter_interrupt.last_interrupt_time = get_tick;
      enter_pressed_event = true;
    }
  }
}

void init_button_interrupt(button_interrupt_t *button_interrupt, IRQn_Type irq)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  GPIO_InitStruct.Pin = button_interrupt->pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_PULLUP;

  HAL_GPIO_Init(button_interrupt->port, &GPIO_InitStruct);

  HAL_NVIC_SetPriority(irq, 0, 0);
  HAL_NVIC_EnableIRQ(irq);
}

void init_my_interrupt(void)
{
  button_left_interrupt.pin = BUTTON_LEFT_PIN;
  button_left_interrupt.port = BUTTON_PORT;
  button_left_interrupt.last_interrupt_time = 0;

  button_right_interrupt.pin = BUTTON_RIGHT_PIN;
  button_right_interrupt.port = BUTTON_PORT;
  button_right_interrupt.last_interrupt_time = 0;

  button_enter_interrupt.pin = BUTTON_ENTER_PIN;
  button_enter_interrupt.port = BUTTON_PORT;
  button_enter_interrupt.last_interrupt_time = 0;

  init_button_interrupt(&button_left_interrupt, EXTI9_5_IRQn);
  init_button_interrupt(&button_right_interrupt, EXTI9_5_IRQn);
  init_button_interrupt(&button_enter_interrupt, EXTI9_5_IRQn);
}

bool button_left_was_pressed(void)
{
  if (left_pressed_event)
  {
    left_pressed_event = false;
    return true;
  }

  return false;
}

bool button_right_was_pressed(void)
{
  if (right_pressed_event)
  {
    right_pressed_event = false;
    return true;
  }

  return false;
}

bool button_enter_was_pressed(void)
{
  if (enter_pressed_event)
  {
    enter_pressed_event = false;
    return true;
  }

  return false;
}