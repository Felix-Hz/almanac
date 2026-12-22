#include "data/update.h"

#include <stdio.h>
#include <string.h>

static const char *const STATES[] = {
    [UPDATE_CHECKING] = "checking", [UPDATE_CURRENT] = "current",   [UPDATE_INSTALLED] = "installed",
    [UPDATE_OFFLINE] = "offline",   [UPDATE_REJECTED] = "rejected", [UPDATE_FAILED] = "failed",
};

static bool tag_valid(const char *tag)
{
    return tag[0] == 'v' && tag[1] != '\0' && strspn(tag + 1, "0123456789.") == strlen(tag + 1);
}

int update_status_parse(const char *text, update_status_t *out)
{
    *out = (update_status_t){.state = UPDATE_NONE};
    char word[16], tag[UPDATE_TAG_MAX] = "";
    long long at;
    int n = text != NULL ? sscanf(text, "%15s %lld %23s", word, &at, tag) : 0;
    if (n < 2 || at <= 0) {
        return -1;
    }
    for (size_t i = 1; i < sizeof STATES / sizeof STATES[0]; i++) {
        if (strcmp(word, STATES[i]) == 0) {
            out->state = (update_state_t)i;
        }
    }
    if (out->state == UPDATE_NONE) {
        return -1;
    }
    out->at = (time_t)at;
    if (n == 3 && tag_valid(tag)) {
        snprintf(out->tag, sizeof out->tag, "%s", tag);
    }
    return 0;
}

bool update_status_busy(const update_status_t *s, time_t now)
{
    return s->state == UPDATE_CHECKING && now - s->at < UPDATE_STUCK_S;
}

static void format_when(time_t at, time_t now, char *out, size_t n)
{
    struct tm then, today;
    localtime_r(&at, &then);
    localtime_r(&now, &today);
    bool same_day = then.tm_year == today.tm_year && then.tm_yday == today.tm_yday;
    strftime(out, n, same_day ? "%H:%M" : "%d %b", &then);
}

void update_status_format(const update_status_t *s, time_t now, char *out, size_t n)
{
    if (s->state == UPDATE_NONE) {
        snprintf(out, n, "Not checked yet");
        return;
    }
    if (update_status_busy(s, now)) {
        snprintf(out, n, "Checking...");
        return;
    }
    char when[16];
    format_when(s->at, now, when, sizeof when);
    const char *tag = s->tag[0] != '\0' ? s->tag : "release";
    switch (s->state) {
    case UPDATE_CURRENT:
        snprintf(out, n, "Up to date \xc2\xb7 %s", when);
        break;
    case UPDATE_INSTALLED:
        snprintf(out, n, "Installed %s \xc2\xb7 %s", tag, when);
        break;
    case UPDATE_OFFLINE:
        snprintf(out, n, "Offline \xc2\xb7 %s", when);
        break;
    case UPDATE_REJECTED:
        snprintf(out, n, "Refused %s \xc2\xb7 %s", tag, when);
        break;
    default:
        snprintf(out, n, "Failed \xc2\xb7 %s", when);
        break;
    }
}
