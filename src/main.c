#include "stm32f3xx_hal.h"
#include "ds1307/ds1307.h"
#include "my_display/my_display.h"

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
  init_display();
  ds1307_init();
  set_start_datetime();
}

static bool read_current_datetime(ds1307_datetime_t *datetime)
{
  return ds1307_read_datetime(datetime);
}

static void update_display(const ds1307_datetime_t *datetime)
{
  display_datetime(datetime->day_of_week,
                   datetime->day,
                   datetime->month,
                   datetime->year,
                   datetime->hours,
                   datetime->minutes,
                   datetime->seconds);
}

int main(void)
{
  ds1307_datetime_t datetime;
  uint8_t last_second = 0xFFU;

  app_init();

  while (1)
  {
    if (read_current_datetime(&datetime))
    {
      if (datetime.seconds != last_second)
      {
        update_display(&datetime);
        last_second = datetime.seconds;
      }
    }

    HAL_Delay(50);
  }
}

void SysTick_Handler(void)
{
  HAL_IncTick();
}
