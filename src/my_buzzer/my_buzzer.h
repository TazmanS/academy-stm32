#ifndef MY_BUZZER_H
#define MY_BUZZER_H

typedef enum
{
  BUZZER_C,
  BUZZER_D,
  BUZZER_E,
  BUZZER_OFF
} buzzer_state_t;

void init_my_buzzer(void);
void set_buzzer_state(buzzer_state_t state);

#endif