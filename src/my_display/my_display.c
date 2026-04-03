#include "my_display.h"
#include "stm32f3xx_hal.h"
#include "configs/pins/pins.h"
#include <stdbool.h>

#define TM1650_CTRL_ADDR 0x24U
#define TM1650_DIGIT0_ADDR 0x34U

#define TM1650_CONTROL_ON_BRIGHT_MAX 0x71U

#define TM1650_ACTIVE_DIGITS 4U

static I2C_HandleTypeDef hi2c1;

static const uint8_t digit_to_segment[] = {
    0x3F, 0x06, 0x5B, 0x4F,
    0x66, 0x6D, 0x7D, 0x07,
    0x7F, 0x6F};

static const uint8_t tm1650_digit_addr[TM1650_ACTIVE_DIGITS] = {
    0x34, 0x35, 0x36, 0x37};

static void i2c1_init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_I2C1_CLK_ENABLE();

  GPIO_InitStruct.Pin = DISPLAY_SCL_PIN | DISPLAY_SDA_PIN;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_OD;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  GPIO_InitStruct.Alternate = GPIO_AF4_I2C1;
  HAL_GPIO_Init(DISPLAY_PORT, &GPIO_InitStruct);

  hi2c1.Instance = I2C1;
  hi2c1.Init.Timing = 0x2000090EU;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  HAL_I2C_Init(&hi2c1);
}

static bool tm1650_write_register(uint8_t addr, uint8_t data)
{
  return HAL_I2C_Master_Transmit(&hi2c1, (uint16_t)(addr << 1), &data, 1U, 100U) == HAL_OK;
}

static bool tm1650_apply_control(void)
{
  uint8_t control = TM1650_CONTROL_ON_BRIGHT_MAX;
  return tm1650_write_register(TM1650_CTRL_ADDR, control);
}

void init_display(void)
{
  i2c1_init();

  HAL_Delay(50);
  tm1650_apply_control();
  HAL_Delay(50);
  display_number(0000);
}

void display_digits(const int digits[4], int8_t hidden_digit_index)
{
  uint8_t segments[TM1650_ACTIVE_DIGITS];
  bool ok = true;

  for (uint8_t i = 0; i < TM1650_ACTIVE_DIGITS; i++)
  {
    int d = digits[i];

    if (d < 0)
      d = 0;
    if (d > 9)
      d = 9;

    if ((int8_t)i == hidden_digit_index)
      segments[i] = 0x00;
    else
      segments[i] = digit_to_segment[d];
  }

  for (uint8_t i = 0; i < TM1650_ACTIVE_DIGITS; i++)
    ok &= tm1650_write_register(tm1650_digit_addr[i], segments[i]);

  if (!ok)
  {
    HAL_Delay(10);

    for (uint8_t i = 0; i < TM1650_ACTIVE_DIGITS; i++)
      tm1650_write_register(tm1650_digit_addr[i], segments[i]);

    tm1650_apply_control();
  }
}

void display_number(int num)
{
  int digits[TM1650_ACTIVE_DIGITS];

  if (num < 0)
    num = 0;
  if (num > 9999)
    num = 9999;

  digits[0] = (num / 1000) % 10;
  digits[1] = (num / 100) % 10;
  digits[2] = (num / 10) % 10;
  digits[3] = num % 10;

  display_digits(digits, -1);
}
