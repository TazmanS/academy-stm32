#include "stm32f3xx_hal.h"
#include "stdio.h"

#include "my_buzzer/my_buzzer.h"
#include "my_display/my_display.h"
#include "my_encoder/my_encoder.h"
#include "my_interrupt/my_interrupt.h"
#include "my_uart/my_uart.h"

#define BLINK_PERIOD_MS 500U

static int compose_number(const int digits[4])
{
  return digits[0] * 1000 + digits[1] * 100 + digits[2] * 10 + digits[3];
}

static const int main_code = 1234;

int main(void)
{
  HAL_Init();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  init_encoder();
  init_display();
  init_uart2();
  init_my_interrupt();
  init_buzzer();
  buzzer_set_volume(90);

  printf("Hello, STM32F3!\r\n");

  int digits[4] = {0, 0, 0, 0};
  uint8_t selected_digit = 0;
  int32_t last_encoder_counter = encoder_get_counter();
  bool selected_digit_visible = true;
  uint32_t last_blink_tick = HAL_GetTick();

  display_digits(digits, -1);
  printf("Selected digit: %u\r\n", (unsigned)selected_digit);

  while (1)
  {
    bool need_display_update = false;

    if (button_left_was_pressed())
    {
      selected_digit = (uint8_t)((selected_digit + 3) % 4);
      selected_digit_visible = true;
      last_blink_tick = HAL_GetTick();
      need_display_update = true;
      printf("Selected digit: %u\r\n", (unsigned)selected_digit);
    }

    if (button_right_was_pressed())
    {
      selected_digit = (uint8_t)((selected_digit + 1) % 4);
      selected_digit_visible = true;
      last_blink_tick = HAL_GetTick();
      need_display_update = true;
      printf("Selected digit: %u\r\n", (unsigned)selected_digit);
    }

    if (button_enter_was_pressed())
    {
      int entered_code = compose_number(digits);

      printf("Current value: %d\r\n", entered_code);

      if (entered_code == main_code)
      {
        printf("Code correct\r\n");
        buzzer_success_signal();
      }
      else
      {
        printf("Code wrong\r\n");
        buzzer_error_signal();
      }
    }

    if (encoder_update())
    {
      int32_t encoder_counter = encoder_get_counter();
      int32_t delta = encoder_counter - last_encoder_counter;

      if (delta != 0)
      {
        digits[selected_digit] += (int)delta;

        while (digits[selected_digit] < 0)
          digits[selected_digit] += 10;
        while (digits[selected_digit] > 9)
          digits[selected_digit] -= 10;

        last_encoder_counter = encoder_counter;
        need_display_update = true;
      }
    }

    if ((HAL_GetTick() - last_blink_tick) >= BLINK_PERIOD_MS)
    {
      selected_digit_visible = !selected_digit_visible;
      last_blink_tick = HAL_GetTick();
      need_display_update = true;
    }

    if (need_display_update)
    {
      int value = compose_number(digits);
      int8_t hidden_digit = selected_digit_visible ? -1 : (int8_t)selected_digit;
      display_digits(digits, hidden_digit);
      printf("Value: %04d (selected: %u)\r\n", value, (unsigned)selected_digit);
    }

    HAL_Delay(20);
  }
}

void SysTick_Handler(void)
{
  HAL_IncTick();
}
