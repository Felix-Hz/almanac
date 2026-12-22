#include "data/apt.h"

#include <stdio.h>
#include <string.h>

static void copy_field(char *dst, size_t cap, const char *src, size_t n)
{
    n = n < cap - 1 ? n : cap - 1;
    memcpy(dst, src, n);
    dst[n] = '\0';
}

static void record(apt_history_t *s, const char *name, size_t name_len, const char *from,
                   size_t from_len, const char *to, size_t to_len)
{
    for (size_t i = 0; i < s->count; i++) {
        if (strlen(s->out[i].name) == name_len && strncmp(s->out[i].name, name, name_len) == 0) {
            copy_field(s->out[i].to, sizeof s->out[i].to, to, to_len);
            return;
        }
    }
    s->total++;
    if (s->count == s->max) {
        return;
    }
    upgrade_t *u = &s->out[s->count++];
    copy_field(u->name, sizeof u->name, name, name_len);
    copy_field(u->from, sizeof u->from, from, from_len);
    copy_field(u->to, sizeof u->to, to, to_len);
}

static void parse_item(apt_history_t *s, const char *t)
{
    while (*t == ',' || *t == ' ') {
        t++;
    }
    const char *open = strchr(t, '(');
    if (open == NULL) {
        return;
    }
    const char *name_end = t;
    while (name_end < open && *name_end != ':' && *name_end != ' ') {
        name_end++;
    }
    const char *from = open + 1;
    const char *comma = strstr(from, ", ");
    if (comma == NULL || name_end == t) {
        return;
    }
    const char *to = comma + 2;
    record(s, t, (size_t)(name_end - t), from, (size_t)(comma - from), to, strlen(to));
}

static void parse_date(apt_history_t *s, const char *t)
{
    struct tm tm = {.tm_isdst = -1};
    if (sscanf(t, " %d-%d-%d %d:%d:%d", &tm.tm_year, &tm.tm_mon, &tm.tm_mday, &tm.tm_hour,
               &tm.tm_min, &tm.tm_sec) != 6) {
        s->in_window = false;
        return;
    }
    tm.tm_year -= 1900;
    tm.tm_mon -= 1;
    s->in_window = mktime(&tm) >= s->since;
}

static void end_token(apt_history_t *s)
{
    s->token[s->len] = '\0';
    if (!s->overflow) {
        if (s->mode == APT_DATE) {
            parse_date(s, s->token);
        } else if (s->mode == APT_ITEMS) {
            parse_item(s, s->token);
        }
    }
    s->len = 0;
    s->overflow = false;
}

static void push(apt_history_t *s, char c)
{
    if (s->len < APT_TOKEN_MAX - 1) {
        s->token[s->len++] = c;
    } else {
        s->overflow = true;
    }
}

void apt_history_init(apt_history_t *s, time_t since, upgrade_t *out, size_t max)
{
    *s = (apt_history_t){.since = since, .out = out, .max = max, .mode = APT_KEY};
}

void apt_history_feed(apt_history_t *s, const char *buf, size_t n)
{
    for (size_t i = 0; i < n; i++) {
        char c = buf[i];
        if (c == '\n') {
            if (s->mode == APT_DATE) {
                end_token(s);
            }
            s->len = 0;
            s->overflow = false;
            s->mode = APT_KEY;
            continue;
        }
        switch (s->mode) {
        case APT_KEY:
            if (c == ':') {
                s->token[s->len] = '\0';
                if (strcmp(s->token, "Start-Date") == 0) {
                    s->mode = APT_DATE;
                } else if (strcmp(s->token, "Upgrade") == 0 && s->in_window) {
                    s->mode = APT_ITEMS;
                } else {
                    s->mode = APT_SKIP;
                }
                s->len = 0;
                s->overflow = false;
            } else {
                push(s, c);
            }
            break;
        case APT_DATE:
            push(s, c);
            break;
        case APT_ITEMS:
            if (c == ')') {
                end_token(s);
            } else {
                push(s, c);
            }
            break;
        case APT_SKIP:
            break;
        }
    }
}

void apt_history_finish(apt_history_t *s)
{
    if (s->mode == APT_DATE) {
        end_token(s);
    }
}
