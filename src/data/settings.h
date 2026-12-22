#ifndef ALMANAC_DATA_SETTINGS_H
#define ALMANAC_DATA_SETTINGS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { SETTINGS_PIN_MAX = 4, SETTINGS_OFF = -1, SETTINGS_TEXT_MAX = 256 };

typedef struct {
    int rotate_s;
    int off_start_min, off_end_min;
    uint32_t pinned;
    bool flipped;
} settings_t;

settings_t settings_defaults(void);
void settings_parse(const char *text, const char *const *keys, size_t key_count, settings_t *out);
int settings_write(const settings_t *s, const char *const *keys, size_t key_count, char *out,
                   size_t n);
bool settings_rotate_valid(int seconds);
int settings_pin_count(uint32_t pinned);
bool settings_off_now(const settings_t *s, int minute_of_day);

#endif
