#include "bme280.h"
#include "stm32f3xx_hal.h"
#include <stdint.h>

#define BME280_CHIP_ID 0x60

#define BME280_SPI SPI1
#define BME280_CS_GPIO_PORT GPIOA
#define BME280_CS_PIN GPIO_PIN_4

#define BME280_REG_CALIB_00 0x88
#define BME280_REG_CALIB_26 0xE1
#define BME280_REG_ID 0xD0
#define BME280_REG_RESET 0xE0
#define BME280_REG_CTRL_HUM 0xF2
#define BME280_REG_STATUS 0xF3
#define BME280_REG_CTRL_MEAS 0xF4
#define BME280_REG_CONFIG 0xF5
#define BME280_REG_PRESS_MSB 0xF7

static SPI_HandleTypeDef hspi1;

static uint16_t dig_t1;
static int16_t dig_t2;
static int16_t dig_t3;
static uint16_t dig_p1;
static int16_t dig_p2;
static int16_t dig_p3;
static int16_t dig_p4;
static int16_t dig_p5;
static int16_t dig_p6;
static int16_t dig_p7;
static int16_t dig_p8;
static int16_t dig_p9;
static uint8_t dig_h1;
static int16_t dig_h2;
static uint8_t dig_h3;
static int16_t dig_h4;
static int16_t dig_h5;
static int8_t dig_h6;

static int32_t t_fine;

static void bme280_cs_low(void)
{
  HAL_GPIO_WritePin(BME280_CS_GPIO_PORT, BME280_CS_PIN, GPIO_PIN_RESET);
}

static void bme280_cs_high(void)
{
  HAL_GPIO_WritePin(BME280_CS_GPIO_PORT, BME280_CS_PIN, GPIO_PIN_SET);
}

static void spi1_init(void)
{
  GPIO_InitTypeDef gpio_init = {0};

  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_SPI1_CLK_ENABLE();

  gpio_init.Pin = GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7;
  gpio_init.Mode = GPIO_MODE_AF_PP;
  gpio_init.Pull = GPIO_NOPULL;
  gpio_init.Speed = GPIO_SPEED_FREQ_HIGH;
  gpio_init.Alternate = GPIO_AF5_SPI1;
  HAL_GPIO_Init(GPIOA, &gpio_init);

  gpio_init.Pin = BME280_CS_PIN;
  gpio_init.Mode = GPIO_MODE_OUTPUT_PP;
  gpio_init.Pull = GPIO_NOPULL;
  gpio_init.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(BME280_CS_GPIO_PORT, &gpio_init);
  bme280_cs_high();

  hspi1.Instance = BME280_SPI;
  hspi1.Init.Mode = SPI_MODE_MASTER;
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_16;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 7;
  HAL_SPI_Init(&hspi1);
}

static bool bme280_read_regs(uint8_t reg, uint8_t *buffer, uint16_t size)
{
  uint8_t addr = (uint8_t)(reg | 0x80);
  bool ok = true;

  if (size == 0)
    return false;

  bme280_cs_low();
  if (HAL_SPI_Transmit(&hspi1, &addr, 1, 100) != HAL_OK)
    ok = false;

  if (ok && HAL_SPI_Receive(&hspi1, buffer, size, 100) != HAL_OK)
    ok = false;

  bme280_cs_high();
  return ok;
}

static bool bme280_write_reg(uint8_t reg, uint8_t value)
{
  uint8_t payload[2] = {(uint8_t)(reg & 0x7F), value};
  bool ok;

  bme280_cs_low();
  ok = HAL_SPI_Transmit(&hspi1, payload, sizeof(payload), 100) == HAL_OK;
  bme280_cs_high();

  return ok;
}

static uint16_t u16_le(const uint8_t *data)
{
  return (uint16_t)((uint16_t)data[0] | ((uint16_t)data[1] << 8));
}

static int16_t s16_le(const uint8_t *data)
{
  return (int16_t)u16_le(data);
}

static bool bme280_read_calibration(void)
{
  uint8_t calib_00[26];
  uint8_t calib_26[7];

  if (!bme280_read_regs(BME280_REG_CALIB_00, calib_00, sizeof(calib_00)))
    return false;

  if (!bme280_read_regs(BME280_REG_CALIB_26, calib_26, sizeof(calib_26)))
    return false;

  dig_t1 = u16_le(&calib_00[0]);
  dig_t2 = s16_le(&calib_00[2]);
  dig_t3 = s16_le(&calib_00[4]);
  dig_p1 = u16_le(&calib_00[6]);
  dig_p2 = s16_le(&calib_00[8]);
  dig_p3 = s16_le(&calib_00[10]);
  dig_p4 = s16_le(&calib_00[12]);
  dig_p5 = s16_le(&calib_00[14]);
  dig_p6 = s16_le(&calib_00[16]);
  dig_p7 = s16_le(&calib_00[18]);
  dig_p8 = s16_le(&calib_00[20]);
  dig_p9 = s16_le(&calib_00[22]);
  dig_h1 = calib_00[25];

  dig_h2 = s16_le(&calib_26[0]);
  dig_h3 = calib_26[2];
  dig_h4 = (int16_t)(((int16_t)calib_26[3] << 4) | (calib_26[4] & 0x0F));
  dig_h5 = (int16_t)(((int16_t)calib_26[5] << 4) | (calib_26[4] >> 4));
  dig_h6 = (int8_t)calib_26[6];

  return true;
}

static bool bme280_wait_nvm_copy(void)
{
  uint32_t start = HAL_GetTick();
  uint8_t status = 0;

  while ((HAL_GetTick() - start) < 100)
  {
    if (!bme280_read_regs(BME280_REG_STATUS, &status, 1))
      return false;

    if ((status & 0x01) == 0)
      return true;
  }

  return false;
}

bool bme280_init(void)
{
  uint8_t id = 0;

  spi1_init();

  if (!bme280_read_regs(BME280_REG_ID, &id, 1))
    return false;

  if (id != BME280_CHIP_ID)
    return false;

  if (!bme280_write_reg(BME280_REG_RESET, 0xB6))
    return false;

  if (!bme280_wait_nvm_copy())
    return false;

  if (!bme280_read_calibration())
    return false;

  if (!bme280_write_reg(BME280_REG_CTRL_HUM, 0x01))
    return false;

  if (!bme280_write_reg(BME280_REG_CTRL_MEAS, 0x27))
    return false;

  if (!bme280_write_reg(BME280_REG_CONFIG, 0xA0))
    return false;

  return true;
}

static float compensate_temperature(int32_t adc_t)
{
  int32_t var1;
  int32_t var2;
  int32_t temperature;

  var1 = ((((adc_t >> 3) - ((int32_t)dig_t1 << 1))) * ((int32_t)dig_t2)) >> 11;
  var2 = (((((adc_t >> 4) - ((int32_t)dig_t1)) * ((adc_t >> 4) - ((int32_t)dig_t1))) >> 12) * ((int32_t)dig_t3)) >> 14;
  t_fine = var1 + var2;
  temperature = (t_fine * 5 + 128) >> 8;

  return (float)temperature / 100.0f;
}

static float compensate_pressure(int32_t adc_p)
{
  int64_t var1;
  int64_t var2;
  int64_t pressure;

  var1 = ((int64_t)t_fine) - 128000;
  var2 = var1 * var1 * (int64_t)dig_p6;
  var2 = var2 + ((var1 * (int64_t)dig_p5) << 17);
  var2 = var2 + (((int64_t)dig_p4) << 35);
  var1 = ((var1 * var1 * (int64_t)dig_p3) >> 8) + ((var1 * (int64_t)dig_p2) << 12);
  var1 = (((((int64_t)1) << 47) + var1)) * ((int64_t)dig_p1) >> 33;

  if (var1 == 0)
    return 0.0f;

  pressure = 1048576 - adc_p;
  pressure = (((pressure << 31) - var2) * 3125) / var1;
  var1 = (((int64_t)dig_p9) * (pressure >> 13) * (pressure >> 13)) >> 25;
  var2 = (((int64_t)dig_p8) * pressure) >> 19;
  pressure = ((pressure + var1 + var2) >> 8) + (((int64_t)dig_p7) << 4);

  return ((float)pressure / 256.0f) / 100.0f;
}

static float compensate_humidity(int32_t adc_h)
{
  int32_t var_h;

  var_h = t_fine - ((int32_t)76800);
  var_h = (((((adc_h << 14) - (((int32_t)dig_h4) << 20) - (((int32_t)dig_h5) * var_h)) + ((int32_t)16384)) >> 15) *
           (((((((var_h * ((int32_t)dig_h6)) >> 10) * (((var_h * ((int32_t)dig_h3)) >> 11) + ((int32_t)32768))) >> 10) +
              ((int32_t)2097152)) *
                 ((int32_t)dig_h2) +
             8192) >>
            14));
  var_h = var_h - (((((var_h >> 15) * (var_h >> 15)) >> 7) * ((int32_t)dig_h1)) >> 4);

  if (var_h < 0)
    var_h = 0;
  if (var_h > 419430400)
    var_h = 419430400;

  return (float)(var_h >> 12) / 1024.0f;
}

bool bme280_read(float *temperature_c, float *humidity_rh, float *pressure_hpa)
{
  uint8_t raw[8];
  int32_t adc_p;
  int32_t adc_t;
  int32_t adc_h;
  float t;
  float h;
  float p;

  if (temperature_c == 0 || humidity_rh == 0 || pressure_hpa == 0)
    return false;

  if (!bme280_read_regs(BME280_REG_PRESS_MSB, raw, sizeof(raw)))
    return false;

  adc_p = (int32_t)(((uint32_t)raw[0] << 12) | ((uint32_t)raw[1] << 4) | ((uint32_t)raw[2] >> 4));
  adc_t = (int32_t)(((uint32_t)raw[3] << 12) | ((uint32_t)raw[4] << 4) | ((uint32_t)raw[5] >> 4));
  adc_h = (int32_t)(((uint32_t)raw[6] << 8) | (uint32_t)raw[7]);

  t = compensate_temperature(adc_t);
  p = compensate_pressure(adc_p);
  h = compensate_humidity(adc_h);

  if (h < 0.0f)
    h = 0.0f;
  if (h > 100.0f)
    h = 100.0f;

  *temperature_c = t;
  *humidity_rh = h;
  *pressure_hpa = p;

  return true;
}
