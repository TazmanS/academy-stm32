#include "ds1307.h"
#include "stm32f3xx_hal.h"

#define DS1307_I2C_ADDR 0x68U

static I2C_HandleTypeDef hi2c1;

static void i2c1_init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_I2C1_CLK_ENABLE();

  GPIO_InitStruct.Pin = GPIO_PIN_8 | GPIO_PIN_9;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_OD;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  GPIO_InitStruct.Alternate = GPIO_AF4_I2C1;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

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

static uint8_t bcd_to_dec(uint8_t bcd)
{
  return (uint8_t)(((bcd >> 4U) * 10U) + (bcd & 0x0FU));
}

static uint8_t dec_to_bcd(uint8_t dec)
{
  return (uint8_t)(((dec / 10U) << 4U) | (dec % 10U));
}

static bool ds1307_write_register(uint8_t reg, uint8_t value)
{
  uint8_t payload[2] = {reg, value};

  return HAL_I2C_Master_Transmit(&hi2c1, (uint16_t)(DS1307_I2C_ADDR << 1), payload, sizeof(payload), 100U) == HAL_OK;
}

void ds1307_init(void)
{
  uint8_t reg = 0x00U;
  uint8_t sec = 0;

  i2c1_init();

  if (HAL_I2C_Master_Transmit(&hi2c1, (uint16_t)(DS1307_I2C_ADDR << 1), &reg, 1U, 100U) != HAL_OK)
    return;

  if (HAL_I2C_Master_Receive(&hi2c1, (uint16_t)(DS1307_I2C_ADDR << 1), &sec, 1U, 100U) != HAL_OK)
    return;

  if ((sec & 0x80U) != 0U)
    ds1307_write_register(0x00U, (uint8_t)(sec & 0x7FU));
}

bool ds1307_read_datetime(ds1307_datetime_t *datetime)
{
  uint8_t reg = 0x00U;
  uint8_t raw[7];

  if (datetime == 0)
    return false;

  if (HAL_I2C_Master_Transmit(&hi2c1, (uint16_t)(DS1307_I2C_ADDR << 1), &reg, 1U, 100U) != HAL_OK)
    return false;

  if (HAL_I2C_Master_Receive(&hi2c1, (uint16_t)(DS1307_I2C_ADDR << 1), raw, sizeof(raw), 100U) != HAL_OK)
    return false;

  datetime->seconds = bcd_to_dec((uint8_t)(raw[0] & 0x7FU));
  datetime->minutes = bcd_to_dec((uint8_t)(raw[1] & 0x7FU));
  datetime->hours = bcd_to_dec((uint8_t)(raw[2] & 0x3FU));
  datetime->day_of_week = bcd_to_dec((uint8_t)(raw[3] & 0x07U));
  datetime->day = bcd_to_dec((uint8_t)(raw[4] & 0x3FU));
  datetime->month = bcd_to_dec((uint8_t)(raw[5] & 0x1FU));
  datetime->year = (uint16_t)(2000U + bcd_to_dec(raw[6]));

  return true;
}

bool ds1307_set_datetime(const ds1307_datetime_t *datetime)
{
  uint8_t payload[8];
  uint8_t year;

  if (datetime == 0)
    return false;

  if (datetime->seconds > 59U || datetime->minutes > 59U || datetime->hours > 23U)
    return false;

  if (datetime->day_of_week < 1U || datetime->day_of_week > 7U)
    return false;

  if (datetime->day < 1U || datetime->day > 31U)
    return false;

  if (datetime->month < 1U || datetime->month > 12U)
    return false;

  if (datetime->year < 2000U || datetime->year > 2099U)
    return false;

  year = (uint8_t)(datetime->year - 2000U);

  payload[0] = 0x00U;
  payload[1] = dec_to_bcd(datetime->seconds);
  payload[2] = dec_to_bcd(datetime->minutes);
  payload[3] = dec_to_bcd(datetime->hours);
  payload[4] = dec_to_bcd(datetime->day_of_week);
  payload[5] = dec_to_bcd(datetime->day);
  payload[6] = dec_to_bcd(datetime->month);
  payload[7] = dec_to_bcd(year);

  return HAL_I2C_Master_Transmit(&hi2c1, (uint16_t)(DS1307_I2C_ADDR << 1), payload, sizeof(payload), 100U) == HAL_OK;
}
