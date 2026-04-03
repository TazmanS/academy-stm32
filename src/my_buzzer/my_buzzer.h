#ifndef MY_BUZZER_H
#define MY_BUZZER_H

#include <stdint.h>

void init_buzzer(void);
void buzzer_set_volume(uint8_t volume_percent);
void buzzer_success_signal(void);
void buzzer_error_signal(void);

#endif
