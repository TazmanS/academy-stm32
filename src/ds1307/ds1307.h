#ifndef DS1307_H
#define DS1307_H

#include <stdbool.h>
#include <stdint.h>

typedef struct
{
  uint8_t seconds;
  uint8_t minutes;
  uint8_t hours;
  uint8_t day_of_week;
  uint8_t day;
  uint8_t month;
  uint16_t year;
} ds1307_datetime_t;

void ds1307_init(void);
bool ds1307_read_datetime(ds1307_datetime_t *datetime);
bool ds1307_set_datetime(const ds1307_datetime_t *datetime);

#endif
