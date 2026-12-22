#ifndef ALMANAC_DATA_HISTORY_H
#define ALMANAC_DATA_HISTORY_H

#include <stdbool.h>
#include <stddef.h>
#include <time.h>

enum {
    HISTORY_HOURS = 7 * 24,
    HISTORY_DAYS = 7,
    HISTORY_LINE_MAX = 112,
    HISTORY_TEXT_MAX = HISTORY_HOURS * HISTORY_LINE_MAX + 32,
};

typedef struct {
    long hour;
    unsigned long long rx, tx;
    double peak_down, peak_up;
    double speed_sum, speed_min;
    int speed_count;
} history_hour_t;

typedef struct {
    history_hour_t slots[HISTORY_HOURS];
    time_t last_speed;
} history_t;

typedef struct {
    unsigned long long rx, tx;
    double peak_down;
    double speed_avg, speed_min;
    int speed_count;
} history_span_t;

typedef struct {
    int year, month, day, wday;
    history_span_t span;
} history_day_t;

void history_traffic(history_t *h, time_t t0, time_t t1, unsigned long long rx,
                     unsigned long long tx);
void history_speed(history_t *h, time_t at, double bps);
history_span_t history_week(const history_t *h, time_t now);
size_t history_days(const history_t *h, time_t now, history_day_t *out, size_t max);
int history_write(const history_t *h, time_t now, char *out, size_t n);
void history_parse(const char *text, history_t *out);

#endif
