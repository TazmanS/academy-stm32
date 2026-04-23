#include "stm32f3xx_hal.h"
#include "ds1307/ds1307.h"
#include "my_display/my_display.h"
#include "bme280/bme280.h"
#include "logger/logger.h"
#include <stdbool.h>

static void set_start_datetime(void)
{
  ds1307_datetime_t start_datetime;

  start_datetime.seconds = 0;
  start_datetime.minutes = 33;
  start_datetime.hours = 15;
  start_datetime.day_of_week = 7;
  start_datetime.day = 22;
  start_datetime.month = 4;
  start_datetime.year = 2026;

  ds1307_set_datetime(&start_datetime);
}

static void app_init(void)
{
  HAL_Init();
  logger_init();
  init_display();
  ds1307_init();
  bme280_init();
  set_start_datetime();
}

static bool read_current_datetime(ds1307_datetime_t *datetime)
{
  return ds1307_read_datetime(datetime);
}

static void update_display(const ds1307_datetime_t *datetime,
                           float temperature_c,
                           float humidity_rh,
                           float pressure_hpa)
{
  display_datetime(datetime->day_of_week,
                   datetime->day,
                   datetime->month,
                   datetime->year,
                   datetime->hours,
                   datetime->minutes,
                   datetime->seconds,
                   temperature_c,
                   humidity_rh,
                   pressure_hpa);
}

int main(void)
{
  ds1307_datetime_t datetime;
  uint8_t last_second = 0xFF;
  uint32_t last_datetime_poll_ms = 0;
  uint32_t last_bme_poll_ms = 0;
  int32_t temp_tenths;
  int32_t temp_abs_tenths;
  uint32_t rh_rounded;
  uint32_t pressure_rounded;
  float temperature_c = 0.0f;
  float humidity_rh = 0.0f;
  float pressure_hpa = 0.0f;

  app_init();
  logger_logf("Application started");

  while (1)
  {
    uint32_t now = HAL_GetTick();

    if ((now - last_bme_poll_ms) >= 1000)
    {
      bme280_read(&temperature_c, &humidity_rh, &pressure_hpa);
      last_bme_poll_ms = now;
    }

    if ((now - last_datetime_poll_ms) >= 50)
    {
      if (read_current_datetime(&datetime))
      {
        if (datetime.seconds != last_second)
        {
          temp_tenths = (int32_t)(temperature_c * 10.0f + (temperature_c >= 0.0f ? 0.5f : -0.5f));
          temp_abs_tenths = temp_tenths < 0 ? -temp_tenths : temp_tenths;
          rh_rounded = (uint32_t)(humidity_rh + 0.5f);
          pressure_rounded = (uint32_t)(pressure_hpa + 0.5f);

          update_display(&datetime, temperature_c, humidity_rh, pressure_hpa);
          logger_logf("%02u:%02u:%02u %02u.%02u.%04u T:%s%ld.%ldC RH:%lu%% P:%luhPa",
                      datetime.hours,
                      datetime.minutes,
                      datetime.seconds,
                      datetime.day,
                      datetime.month,
                      datetime.year,
                      temp_tenths < 0 ? "-" : "",
                      (long)(temp_abs_tenths / 10),
                      (long)(temp_abs_tenths % 10),
                      (unsigned long)rh_rounded,
                      (unsigned long)pressure_rounded);
          last_second = datetime.seconds;
        }
      }

      last_datetime_poll_ms = now;
    }
  }
}

void SysTick_Handler(void)
{
  HAL_IncTick();
}
