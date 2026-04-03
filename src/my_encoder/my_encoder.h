#ifndef MY_ENCODER_H
#define MY_ENCODER_H

#include <stdbool.h>
#include <stdint.h>

void init_encoder(void);
bool encoder_update(void);
int32_t encoder_get_counter(void);

#endif
