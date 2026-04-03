#ifndef MY_INTERRUPT_H
#define MY_INTERRUPT_H

#include <stdbool.h>

void init_my_interrupt(void);
bool button_left_was_pressed(void);
bool button_right_was_pressed(void);
bool button_enter_was_pressed(void);

#endif