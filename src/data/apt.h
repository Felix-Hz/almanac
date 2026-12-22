#ifndef ALMANAC_DATA_APT_H
#define ALMANAC_DATA_APT_H

#include "data/lists.h"

#include <stdbool.h>
#include <stddef.h>
#include <time.h>

enum { APT_TOKEN_MAX = 160 };

typedef enum { APT_KEY, APT_DATE, APT_ITEMS, APT_SKIP } apt_mode_t;

typedef struct {
    time_t since;
    upgrade_t *out;
    size_t max;
    size_t count;
    int total;
    apt_mode_t mode;
    bool in_window;
    char token[APT_TOKEN_MAX];
    size_t len;
    bool overflow;
} apt_history_t;

void apt_history_init(apt_history_t *s, time_t since, upgrade_t *out, size_t max);
void apt_history_feed(apt_history_t *s, const char *buf, size_t n);
void apt_history_finish(apt_history_t *s);

#endif
