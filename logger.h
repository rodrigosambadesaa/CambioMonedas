#ifndef LOGGER_H
#define LOGGER_H

#include <stdio.h>

int logger_init(const char *path);
void logger_close(void);
/* Report any formatting, write, flush or close failure in this session. */
int logger_close_checked(void);
void logger_info(const char *fmt, ...);
void logger_error(const char *fmt, ...);

#endif
