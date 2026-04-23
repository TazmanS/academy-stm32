#ifndef MY_DISPLAY_H
#define MY_DISPLAY_H

#include <stdbool.h>
#include <stdint.h>

void init_display(void);
void display_number(int num);
void display_digits(const int digits[4], int8_t hidden_digit_index);
void display_time(uint8_t hours, uint8_t minutes, bool show_colon);
void display_clock(uint8_t hours, uint8_t minutes, uint8_t seconds, bool show_separators);
void display_datetime(uint8_t day_of_week,
                      uint8_t day,
                      uint8_t month,
                      uint16_t year,
                      uint8_t hours,
                      uint8_t minutes,
                      uint8_t seconds,
                      float temperature_c,
                      float humidity_rh,
                      float pressure_hpa);

#endif