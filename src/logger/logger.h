#ifndef LOGGER_H
#define LOGGER_H

#include <stdbool.h>

bool logger_init(void);
void logger_logf(const char *format, ...);

#endif
