#ifndef MY_DISPLAY_H
#define MY_DISPLAY_H

#include <stdint.h>

void init_display(void);
void display_number(int num);
void display_digits(const int digits[4], int8_t hidden_digit_index);

#endif
