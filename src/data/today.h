#ifndef ALMANAC_DATA_TODAY_H
#define ALMANAC_DATA_TODAY_H

#include <time.h>

typedef struct {
    time_t now;
    long uptime_s;
    int upgraded;
} today_input_t;

typedef struct {
    char time[8];
    char date[40];
    char zone[32];
    char week[16];
    char upgraded[24];
    char uptime[24];
} today_view_t;

void today_format(const today_input_t *in, today_view_t *out);

#endif
