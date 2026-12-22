#ifndef ALMANAC_DATA_UPDATE_H
#define ALMANAC_DATA_UPDATE_H

#include <stdbool.h>
#include <stddef.h>
#include <time.h>

enum { UPDATE_TAG_MAX = 24, UPDATE_TEXT_MAX = 48, UPDATE_STUCK_S = 600 };

typedef enum {
    UPDATE_NONE,
    UPDATE_CHECKING,
    UPDATE_CURRENT,
    UPDATE_INSTALLED,
    UPDATE_OFFLINE,
    UPDATE_REJECTED,
    UPDATE_FAILED,
} update_state_t;

typedef struct {
    update_state_t state;
    time_t at;
    char tag[UPDATE_TAG_MAX];
} update_status_t;

int update_status_parse(const char *text, update_status_t *out);
bool update_status_busy(const update_status_t *s, time_t now);
void update_status_format(const update_status_t *s, time_t now, char *out, size_t n);

#endif
