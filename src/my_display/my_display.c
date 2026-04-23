#include "my_display.h"
#include "stm32f3xx_hal.h"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define SSD1306_I2C_ADDR 0x3C
#define SSD1306_WIDTH 128
#define SSD1306_HEIGHT 64
#define SSD1306_PAGE_COUNT (SSD1306_HEIGHT / 8)

#define SSD1306_CONTROL_COMMAND 0x00
#define SSD1306_CONTROL_DATA 0x40

#define DISPLAY_DIGIT_COUNT 4
#define DIGIT_SCALE 4
#define DIGIT_WIDTH 5
#define DIGIT_HEIGHT 7
#define DIGIT_SPACING 1
#define TIME_GROUP_GAP 8
#define COLON_WIDTH 4
#define CLOCK_DIGIT_SCALE 3
#define CLOCK_GROUP_GAP 4
#define CLOCK_SEPARATOR_WIDTH 3

static I2C_HandleTypeDef hi2c1;

static uint8_t ssd1306_buffer[SSD1306_WIDTH * SSD1306_PAGE_COUNT];

static bool ssd1306_update_screen(void);
static void ssd1306_set_pixel(uint8_t x, uint8_t y, bool enabled);

static const uint8_t digit_bitmaps[10][DIGIT_HEIGHT] = {
    {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E},
    {0x04, 0x0C, 0x14, 0x04, 0x04, 0x04, 0x1F},
    {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F},
    {0x1E, 0x01, 0x01, 0x0E, 0x01, 0x01, 0x1E},
    {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02},
    {0x1F, 0x10, 0x10, 0x1E, 0x01, 0x01, 0x1E},
    {0x0E, 0x10, 0x10, 0x1E, 0x11, 0x11, 0x0E},
    {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08},
    {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E},
    {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x01, 0x0E}};

static bool get_glyph_rows(char c, uint8_t rows[DIGIT_HEIGHT])
{
  if (c >= 'a' && c <= 'z')
    c = (char)(c - ('a' - 'A'));

  if (c >= '0' && c <= '9')
  {
    for (uint8_t i = 0; i < DIGIT_HEIGHT; i++)
      rows[i] = digit_bitmaps[c - '0'][i];
    return true;
  }

  switch (c)
  {
  case 'A':
    rows[0] = 0x0E;
    rows[1] = 0x11;
    rows[2] = 0x11;
    rows[3] = 0x1F;
    rows[4] = 0x11;
    rows[5] = 0x11;
    rows[6] = 0x11;
    return true;
  case 'C':
    rows[0] = 0x0E;
    rows[1] = 0x11;
    rows[2] = 0x10;
    rows[3] = 0x10;
    rows[4] = 0x10;
    rows[5] = 0x11;
    rows[6] = 0x0E;
    return true;
  case 'D':
    rows[0] = 0x1E;
    rows[1] = 0x11;
    rows[2] = 0x11;
    rows[3] = 0x11;
    rows[4] = 0x11;
    rows[5] = 0x11;
    rows[6] = 0x1E;
    return true;
  case 'E':
    rows[0] = 0x1F;
    rows[1] = 0x10;
    rows[2] = 0x10;
    rows[3] = 0x1E;
    rows[4] = 0x10;
    rows[5] = 0x10;
    rows[6] = 0x1F;
    return true;
  case 'F':
    rows[0] = 0x1F;
    rows[1] = 0x10;
    rows[2] = 0x10;
    rows[3] = 0x1E;
    rows[4] = 0x10;
    rows[5] = 0x10;
    rows[6] = 0x10;
    return true;
  case 'H':
    rows[0] = 0x11;
    rows[1] = 0x11;
    rows[2] = 0x11;
    rows[3] = 0x1F;
    rows[4] = 0x11;
    rows[5] = 0x11;
    rows[6] = 0x11;
    return true;
  case 'I':
    rows[0] = 0x1F;
    rows[1] = 0x04;
    rows[2] = 0x04;
    rows[3] = 0x04;
    rows[4] = 0x04;
    rows[5] = 0x04;
    rows[6] = 0x1F;
    return true;
  case 'M':
    rows[0] = 0x11;
    rows[1] = 0x1B;
    rows[2] = 0x15;
    rows[3] = 0x15;
    rows[4] = 0x11;
    rows[5] = 0x11;
    rows[6] = 0x11;
    return true;
  case 'N':
    rows[0] = 0x11;
    rows[1] = 0x19;
    rows[2] = 0x15;
    rows[3] = 0x13;
    rows[4] = 0x11;
    rows[5] = 0x11;
    rows[6] = 0x11;
    return true;
  case 'O':
    rows[0] = 0x0E;
    rows[1] = 0x11;
    rows[2] = 0x11;
    rows[3] = 0x11;
    rows[4] = 0x11;
    rows[5] = 0x11;
    rows[6] = 0x0E;
    return true;
  case 'P':
    rows[0] = 0x1E;
    rows[1] = 0x11;
    rows[2] = 0x11;
    rows[3] = 0x1E;
    rows[4] = 0x10;
    rows[5] = 0x10;
    rows[6] = 0x10;
    return true;
  case 'R':
    rows[0] = 0x1E;
    rows[1] = 0x11;
    rows[2] = 0x11;
    rows[3] = 0x1E;
    rows[4] = 0x14;
    rows[5] = 0x12;
    rows[6] = 0x11;
    return true;
  case 'S':
    rows[0] = 0x0F;
    rows[1] = 0x10;
    rows[2] = 0x10;
    rows[3] = 0x0E;
    rows[4] = 0x01;
    rows[5] = 0x01;
    rows[6] = 0x1E;
    return true;
  case 'T':
    rows[0] = 0x1F;
    rows[1] = 0x04;
    rows[2] = 0x04;
    rows[3] = 0x04;
    rows[4] = 0x04;
    rows[5] = 0x04;
    rows[6] = 0x04;
    return true;
  case 'U':
    rows[0] = 0x11;
    rows[1] = 0x11;
    rows[2] = 0x11;
    rows[3] = 0x11;
    rows[4] = 0x11;
    rows[5] = 0x11;
    rows[6] = 0x0E;
    return true;
  case 'W':
    rows[0] = 0x11;
    rows[1] = 0x11;
    rows[2] = 0x11;
    rows[3] = 0x15;
    rows[4] = 0x15;
    rows[5] = 0x15;
    rows[6] = 0x0A;
    return true;
  case '.':
    rows[0] = 0x00;
    rows[1] = 0x00;
    rows[2] = 0x00;
    rows[3] = 0x00;
    rows[4] = 0x00;
    rows[5] = 0x00;
    rows[6] = 0x04;
    return true;
  case ':':
    rows[0] = 0x00;
    rows[1] = 0x04;
    rows[2] = 0x00;
    rows[3] = 0x00;
    rows[4] = 0x04;
    rows[5] = 0x00;
    rows[6] = 0x00;
    return true;
  case '%':
    rows[0] = 0x19;
    rows[1] = 0x19;
    rows[2] = 0x02;
    rows[3] = 0x04;
    rows[4] = 0x08;
    rows[5] = 0x13;
    rows[6] = 0x13;
    return true;
  case '-':
    rows[0] = 0x00;
    rows[1] = 0x00;
    rows[2] = 0x00;
    rows[3] = 0x1F;
    rows[4] = 0x00;
    rows[5] = 0x00;
    rows[6] = 0x00;
    return true;
  case ' ':
    rows[0] = 0x00;
    rows[1] = 0x00;
    rows[2] = 0x00;
    rows[3] = 0x00;
    rows[4] = 0x00;
    rows[5] = 0x00;
    rows[6] = 0x00;
    return true;
  default:
    rows[0] = 0x00;
    rows[1] = 0x00;
    rows[2] = 0x00;
    rows[3] = 0x00;
    rows[4] = 0x00;
    rows[5] = 0x00;
    rows[6] = 0x00;
    return false;
  }
}

static void ssd1306_draw_char(uint8_t x, uint8_t y, char c, uint8_t scale)
{
  uint8_t rows[DIGIT_HEIGHT];

  get_glyph_rows(c, rows);

  for (uint8_t row = 0; row < DIGIT_HEIGHT; row++)
  {
    uint8_t pattern = rows[row];

    for (uint8_t col = 0; col < DIGIT_WIDTH; col++)
    {
      bool pixel_on = (pattern & (1 << (DIGIT_WIDTH - 1 - col))) != 0;

      if (!pixel_on)
        continue;

      for (uint8_t y_scale = 0; y_scale < scale; y_scale++)
      {
        for (uint8_t x_scale = 0; x_scale < scale; x_scale++)
        {
          ssd1306_set_pixel((uint8_t)(x + (col * scale) + x_scale),
                            (uint8_t)(y + (row * scale) + y_scale),
                            true);
        }
      }
    }
  }
}

static uint8_t ssd1306_text_width(const char *text, uint8_t scale)
{
  uint8_t len = (uint8_t)strlen(text);
  uint8_t glyph_width = (uint8_t)(DIGIT_WIDTH * scale);
  uint8_t spacing = scale;

  if (len == 0)
    return 0;

  return (uint8_t)((len * glyph_width) + ((len - 1) * spacing));
}

static void ssd1306_draw_text(uint8_t x, uint8_t y, const char *text, uint8_t scale)
{
  uint8_t glyph_width = (uint8_t)(DIGIT_WIDTH * scale);
  uint8_t spacing = scale;

  while (*text != '\0')
  {
    ssd1306_draw_char(x, y, *text, scale);
    x = (uint8_t)(x + glyph_width + spacing);
    text++;
  }
}

static void fill_2digits(char *dst, uint8_t value)
{
  dst[0] = (char)('0' + ((value / 10) % 10));
  dst[1] = (char)('0' + (value % 10));
}

static bool ssd1306_write_command(uint8_t command)
{
  uint8_t payload[2] = {SSD1306_CONTROL_COMMAND, command};

  return HAL_I2C_Master_Transmit(&hi2c1, (uint16_t)(SSD1306_I2C_ADDR << 1), payload, sizeof(payload), 100) == HAL_OK;
}

static bool ssd1306_write_data(const uint8_t *data, uint16_t size)
{
  uint8_t payload[SSD1306_WIDTH + 1];

  if (size > SSD1306_WIDTH)
    return false;

  payload[0] = SSD1306_CONTROL_DATA;

  for (uint16_t i = 0; i < size; i++)
    payload[i + 1] = data[i];

  return HAL_I2C_Master_Transmit(&hi2c1, (uint16_t)(SSD1306_I2C_ADDR << 1), payload, size + 1, 100) == HAL_OK;
}

static void ssd1306_clear_buffer(void)
{
  for (uint16_t i = 0; i < sizeof(ssd1306_buffer); i++)
    ssd1306_buffer[i] = 0x00;
}

static void ssd1306_set_pixel(uint8_t x, uint8_t y, bool enabled)
{
  uint16_t index;
  uint8_t mask;

  if (x >= SSD1306_WIDTH || y >= SSD1306_HEIGHT)
    return;

  index = x + ((uint16_t)(y / 8) * SSD1306_WIDTH);
  mask = (uint8_t)(1 << (y % 8));

  if (enabled)
    ssd1306_buffer[index] |= mask;
  else
    ssd1306_buffer[index] &= (uint8_t)~mask;
}

static void ssd1306_draw_digit(uint8_t x, uint8_t y, uint8_t digit, uint8_t scale)
{
  for (uint8_t row = 0; row < DIGIT_HEIGHT; row++)
  {
    uint8_t pattern = digit_bitmaps[digit][row];

    for (uint8_t col = 0; col < DIGIT_WIDTH; col++)
    {
      bool pixel_on = (pattern & (1 << (DIGIT_WIDTH - 1 - col))) != 0;

      if (!pixel_on)
        continue;

      for (uint8_t y_scale = 0; y_scale < scale; y_scale++)
      {
        for (uint8_t x_scale = 0; x_scale < scale; x_scale++)
        {
          ssd1306_set_pixel((uint8_t)(x + (col * scale) + x_scale),
                            (uint8_t)(y + (row * scale) + y_scale),
                            true);
        }
      }
    }
  }
}

static void ssd1306_fill_rect(uint8_t x, uint8_t y, uint8_t width, uint8_t height)
{
  for (uint8_t row = 0; row < height; row++)
  {
    for (uint8_t col = 0; col < width; col++)
      ssd1306_set_pixel((uint8_t)(x + col), (uint8_t)(y + row), true);
  }
}

static void ssd1306_draw_colon(uint8_t x, uint8_t y, uint8_t scale)
{
  uint8_t dot_size = (uint8_t)(scale > 1 ? (scale - 1) : 1);
  uint8_t top_y = (uint8_t)(y + (2 * scale));
  uint8_t bottom_y = (uint8_t)(y + (4 * scale) + dot_size);

  ssd1306_fill_rect(x, top_y, dot_size, dot_size);
  ssd1306_fill_rect(x, bottom_y, dot_size, dot_size);
}

static void ssd1306_render_time_groups(const uint8_t *digits,
                                       uint8_t pair_count,
                                       uint8_t scale,
                                       uint8_t group_gap,
                                       uint8_t separator_width,
                                       bool show_separators)
{
  uint8_t digit_width = (uint8_t)((DIGIT_WIDTH + DIGIT_SPACING) * scale);
  uint8_t total_width = (uint8_t)((pair_count * 2 * digit_width) + ((pair_count - 1) * (group_gap + separator_width)));
  uint8_t origin_x = (uint8_t)((SSD1306_WIDTH - total_width) / 2);
  uint8_t origin_y = (uint8_t)((SSD1306_HEIGHT - (DIGIT_HEIGHT * scale)) / 2);
  uint8_t current_x = origin_x;

  ssd1306_clear_buffer();

  for (uint8_t pair = 0; pair < pair_count; pair++)
  {
    uint8_t digit_index = (uint8_t)(pair * 2);

    ssd1306_draw_digit(current_x, origin_y, digits[digit_index], scale);
    current_x = (uint8_t)(current_x + digit_width);

    ssd1306_draw_digit(current_x, origin_y, digits[digit_index + 1], scale);
    current_x = (uint8_t)(current_x + digit_width);

    if (pair + 1 < pair_count)
    {
      if (show_separators)
        ssd1306_draw_colon((uint8_t)(current_x + (group_gap / 2)), origin_y, scale);

      current_x = (uint8_t)(current_x + group_gap + separator_width);
    }
  }

  ssd1306_update_screen();
}

static bool ssd1306_update_screen(void)
{
  bool ok = true;

  for (uint8_t page = 0; page < SSD1306_PAGE_COUNT; page++)
  {
    ok &= ssd1306_write_command((uint8_t)(0xB0 + page));
    ok &= ssd1306_write_command(0x00);
    ok &= ssd1306_write_command(0x10);
    ok &= ssd1306_write_data(&ssd1306_buffer[page * SSD1306_WIDTH], SSD1306_WIDTH);
  }

  return ok;
}

static bool ssd1306_init_controller(void)
{
  static const uint8_t init_sequence[] = {
      0xAE,
      0xD5, 0x80,
      0xA8, 0x3F,
      0xD3, 0x00,
      0x40,
      0x8D, 0x14,
      0x20, 0x00,
      0xA1,
      0xC8,
      0xDA, 0x12,
      0x81, 0xCF,
      0xD9, 0xF1,
      0xDB, 0x40,
      0xA4,
      0xA6,
      0xAF};

  for (uint8_t i = 0; i < sizeof(init_sequence); i++)
  {
    if (!ssd1306_write_command(init_sequence[i]))
      return false;
  }

  return true;
}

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
  hi2c1.Init.Timing = 0x2000090E;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  HAL_I2C_Init(&hi2c1);
}

void init_display(void)
{
  i2c1_init();

  HAL_Delay(50);
  ssd1306_init_controller();
  ssd1306_clear_buffer();
  ssd1306_update_screen();
  display_number(0000);
}

void display_digits(const int digits[4], int8_t hidden_digit_index)
{
  uint8_t sanitized_digits[DISPLAY_DIGIT_COUNT];
  uint8_t digit_width = (uint8_t)((DIGIT_WIDTH + DIGIT_SPACING) * DIGIT_SCALE);
  uint8_t total_width = (uint8_t)(DISPLAY_DIGIT_COUNT * digit_width);
  uint8_t origin_x = (uint8_t)((SSD1306_WIDTH - total_width) / 2);
  uint8_t origin_y = (uint8_t)((SSD1306_HEIGHT - (DIGIT_HEIGHT * DIGIT_SCALE)) / 2);

  for (uint8_t i = 0; i < DISPLAY_DIGIT_COUNT; i++)
  {
    int d = digits[i];

    if (d < 0)
      d = 0;
    if (d > 9)
      d = 9;

    sanitized_digits[i] = (uint8_t)d;
  }

  ssd1306_clear_buffer();

  for (uint8_t i = 0; i < DISPLAY_DIGIT_COUNT; i++)
  {
    if ((int8_t)i == hidden_digit_index)
      continue;

    ssd1306_draw_digit((uint8_t)(origin_x + (i * digit_width)), origin_y, sanitized_digits[i], DIGIT_SCALE);
  }

  ssd1306_update_screen();
}

void display_time(uint8_t hours, uint8_t minutes, bool show_colon)
{
  uint8_t digits[DISPLAY_DIGIT_COUNT];

  if (hours > 23)
    hours = 23;
  if (minutes > 59)
    minutes = 59;

  digits[0] = (uint8_t)(hours / 10);
  digits[1] = (uint8_t)(hours % 10);
  digits[2] = (uint8_t)(minutes / 10);
  digits[3] = (uint8_t)(minutes % 10);

  ssd1306_render_time_groups(digits, 2, DIGIT_SCALE, TIME_GROUP_GAP, COLON_WIDTH, show_colon);
}

void display_clock(uint8_t hours, uint8_t minutes, uint8_t seconds, bool show_separators)
{
  uint8_t digits[6];

  if (hours > 23)
    hours = 23;
  if (minutes > 59)
    minutes = 59;
  if (seconds > 59)
    seconds = 59;

  digits[0] = (uint8_t)(hours / 10);
  digits[1] = (uint8_t)(hours % 10);
  digits[2] = (uint8_t)(minutes / 10);
  digits[3] = (uint8_t)(minutes % 10);
  digits[4] = (uint8_t)(seconds / 10);
  digits[5] = (uint8_t)(seconds % 10);

  ssd1306_render_time_groups(digits, 3, CLOCK_DIGIT_SCALE, CLOCK_GROUP_GAP, CLOCK_SEPARATOR_WIDTH, show_separators);
}

void display_datetime(uint8_t day_of_week,
                      uint8_t day,
                      uint8_t month,
                      uint16_t year,
                      uint8_t hours,
                      uint8_t minutes,
                      uint8_t seconds,
                      float temperature_c,
                      float humidity_rh,
                      float pressure_hpa)
{
  static const char *weekdays[7] = {
      "SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
  char time_text[9] = "00:00:00";
  char date_text[15] = "SUN 01.01.2000";
  char env_text_1[24];
  char env_text_2[20];
  int32_t temp_tenths;
  int32_t temp_abs_tenths;
  uint32_t rh_rounded;
  uint32_t pressure_rounded;
  uint8_t time_scale = 2;
  uint8_t date_scale = 1;
  uint8_t env_scale = 1;
  uint8_t time_x;
  uint8_t date_x;
  uint8_t env_1_x;
  uint8_t env_2_x;

  if (hours > 23)
    hours = 23;
  if (minutes > 59)
    minutes = 59;
  if (seconds > 59)
    seconds = 59;
  if (day == 0 || day > 31)
    day = 1;
  if (month == 0 || month > 12)
    month = 1;
  if (year < 2000)
    year = 2000;

  fill_2digits(&time_text[0], hours);
  fill_2digits(&time_text[3], minutes);
  fill_2digits(&time_text[6], seconds);

  if (day_of_week >= 1 && day_of_week <= 7)
  {
    date_text[0] = weekdays[day_of_week - 1][0];
    date_text[1] = weekdays[day_of_week - 1][1];
    date_text[2] = weekdays[day_of_week - 1][2];
  }

  fill_2digits(&date_text[4], day);
  fill_2digits(&date_text[7], month);
  date_text[10] = (char)('0' + ((year / 1000) % 10));
  date_text[11] = (char)('0' + ((year / 100) % 10));
  date_text[12] = (char)('0' + ((year / 10) % 10));
  date_text[13] = (char)('0' + (year % 10));

  temp_tenths = (int32_t)(temperature_c * 10.0f + (temperature_c >= 0.0f ? 0.5f : -0.5f));
  temp_abs_tenths = temp_tenths < 0 ? -temp_tenths : temp_tenths;
  rh_rounded = (uint32_t)(humidity_rh + 0.5f);
  pressure_rounded = (uint32_t)(pressure_hpa + 0.5f);

  snprintf(env_text_1,
           sizeof(env_text_1),
           "T:%s%ld.%ldC RH:%lu%%",
           temp_tenths < 0 ? "-" : "",
           (long)(temp_abs_tenths / 10),
           (long)(temp_abs_tenths % 10),
           (unsigned long)rh_rounded);
  snprintf(env_text_2,
           sizeof(env_text_2),
           "P:%luhPa",
           (unsigned long)pressure_rounded);

  time_x = (uint8_t)((SSD1306_WIDTH - ssd1306_text_width(time_text, time_scale)) / 2);
  date_x = (uint8_t)((SSD1306_WIDTH - ssd1306_text_width(date_text, date_scale)) / 2);
  env_1_x = (uint8_t)((SSD1306_WIDTH - ssd1306_text_width(env_text_1, env_scale)) / 2);
  env_2_x = (uint8_t)((SSD1306_WIDTH - ssd1306_text_width(env_text_2, env_scale)) / 2);

  ssd1306_clear_buffer();
  ssd1306_draw_text(time_x, 0, time_text, time_scale);
  ssd1306_draw_text(date_x, 18, date_text, date_scale);
  ssd1306_draw_text(env_1_x, 34, env_text_1, env_scale);
  ssd1306_draw_text(env_2_x, 50, env_text_2, env_scale);
  ssd1306_update_screen();
}

void display_number(int num)
{
  int digits[DISPLAY_DIGIT_COUNT];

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