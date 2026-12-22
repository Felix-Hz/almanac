#include "data/settings.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>

enum { DAY_MIN = 24 * 60, DEFAULT_PINNED = 0x7 };

settings_t settings_defaults(void)
{
    return (settings_t){.rotate_s = 30,
                        .off_start_min = SETTINGS_OFF,
                        .off_end_min = SETTINGS_OFF,
                        .pinned = DEFAULT_PINNED};
}

bool settings_rotate_valid(int seconds)
{
    return seconds == 0 || seconds == 15 || seconds == 30 || seconds == 60;
}

int settings_pin_count(uint32_t pinned)
{
    int n = 0;
    for (; pinned != 0; pinned &= pinned - 1) {
        n++;
    }
    return n;
}

static bool parse_clock(const char *s, int *out)
{
    int h, m;
    char tail;
    if (sscanf(s, "%d:%d%c", &h, &m, &tail) != 2 || h < 0 || h > 23 || m < 0 || m > 59) {
        return false;
    }
    *out = h * 60 + m;
    return true;
}

static uint32_t parse_pinned(char *list, const char *const *keys, size_t key_count)
{
    uint32_t mask = 0;
    char *save = NULL;
    for (char *k = strtok_r(list, ",", &save); k != NULL; k = strtok_r(NULL, ",", &save)) {
        for (size_t i = 0; i < key_count && i < 32; i++) {
            if (strcmp(k, keys[i]) == 0) {
                mask |= 1u << i;
            }
        }
    }
    return mask;
}

static void parse_pair(char *key, char *value, const char *const *keys, size_t key_count,
                       settings_t *out)
{
    int n;
    char tail;
    if (strcmp(key, "rotate") == 0) {
        if (sscanf(value, "%d%c", &n, &tail) == 1 && settings_rotate_valid(n)) {
            out->rotate_s = n;
        }
    } else if (strcmp(key, "off") == 0) {
        char *dash = strchr(value, '-');
        int start, end;
        if (strcmp(value, "never") == 0) {
            out->off_start_min = out->off_end_min = SETTINGS_OFF;
        } else if (dash != NULL) {
            *dash = '\0';
            if (parse_clock(value, &start) && parse_clock(dash + 1, &end) && start != end) {
                out->off_start_min = start;
                out->off_end_min = end;
            }
        }
    } else if (strcmp(key, "screen") == 0) {
        if (strcmp(value, "normal") == 0 || strcmp(value, "flipped") == 0) {
            out->flipped = value[0] == 'f';
        }
    } else if (strcmp(key, "pinned") == 0) {
        uint32_t mask = parse_pinned(value, keys, key_count);
        if (mask != 0 && settings_pin_count(mask) <= SETTINGS_PIN_MAX) {
            out->pinned = mask;
        }
    }
}

void settings_parse(const char *text, const char *const *keys, size_t key_count, settings_t *out)
{
    *out = settings_defaults();
    char line[SETTINGS_TEXT_MAX];
    for (const char *p = text != NULL ? text : ""; *p != '\0';) {
        size_t len = strcspn(p, "\n");
        if (len < sizeof line) {
            memcpy(line, p, len);
            line[len] = '\0';
            char *eq = strchr(line, '=');
            if (line[0] != '#' && eq != NULL) {
                *eq = '\0';
                parse_pair(line, eq + 1, keys, key_count, out);
            }
        }
        p += len;
        p += *p == '\n';
    }
}

int settings_write(const settings_t *s, const char *const *keys, size_t key_count, char *out,
                   size_t n)
{
    char off[16] = "never";
    if (s->off_start_min != SETTINGS_OFF) {
        snprintf(off, sizeof off, "%02d:%02d-%02d:%02d", (s->off_start_min / 60) % 24,
                 s->off_start_min % 60, (s->off_end_min / 60) % 24, s->off_end_min % 60);
    }
    int used = snprintf(out, n, "rotate=%d\noff=%s\nscreen=%s\npinned=", s->rotate_s, off,
                        s->flipped ? "flipped" : "normal");
    bool first = true;
    for (size_t i = 0; i < key_count && i < 32 && used >= 0 && (size_t)used < n; i++) {
        if ((s->pinned & (1u << i)) != 0) {
            used += snprintf(out + used, n - (size_t)used, "%s%s", first ? "" : ",", keys[i]);
            first = false;
        }
    }
    if (used >= 0 && (size_t)used < n) {
        used += snprintf(out + used, n - (size_t)used, "\n");
    }
    return used >= 0 && (size_t)used < n ? used : -ENOSPC;
}

bool settings_off_now(const settings_t *s, int minute_of_day)
{
    if (s->off_start_min == SETTINGS_OFF) {
        return false;
    }
    int m = ((minute_of_day % DAY_MIN) + DAY_MIN) % DAY_MIN;
    if (s->off_start_min < s->off_end_min) {
        return m >= s->off_start_min && m < s->off_end_min;
    }
    return m >= s->off_start_min || m < s->off_end_min;
}
