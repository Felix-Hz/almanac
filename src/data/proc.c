#include "data/proc.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { THROTTLE_UNDERVOLT_NOW = 1 << 0, THROTTLE_UNDERVOLT_SEEN = 1 << 16 };

static int field_kb(const char *text, const char *key, long *out)
{
    const char *p = strstr(text, key);
    if (p == NULL) {
        return -ENOENT;
    }
    char *end;
    long v = strtol(p + strlen(key), &end, 10);
    if (end == p + strlen(key) || v < 0) {
        return -EINVAL;
    }
    *out = v;
    return 0;
}

int proc_parse_meminfo(const char *text, long *total_kb, long *available_kb)
{
    int err = field_kb(text, "MemTotal:", total_kb);
    if (err == 0) {
        err = field_kb(text, "MemAvailable:", available_kb);
    }
    return err;
}

int proc_parse_loadavg(const char *text, double *load1)
{
    char *end;
    double v = strtod(text, &end);
    if (end == text || v < 0) {
        return -EINVAL;
    }
    *load1 = v;
    return 0;
}

int proc_parse_temp(const char *text, double *celsius)
{
    char *end;
    long milli = strtol(text, &end, 10);
    if (end == text) {
        return -EINVAL;
    }
    *celsius = (double)milli / 1000.0;
    return 0;
}

int proc_parse_throttled(const char *text, bool *now, bool *since_boot)
{
    const char *p = strchr(text, '=');
    p = p != NULL ? p + 1 : text;
    char *end;
    unsigned long v = strtoul(p, &end, 16);
    if (end == p) {
        return -EINVAL;
    }
    *now = (v & THROTTLE_UNDERVOLT_NOW) != 0;
    *since_boot = (v & THROTTLE_UNDERVOLT_SEEN) != 0;
    return 0;
}

int proc_parse_wireless(const char *text, const char *iface, int *dbm)
{
    size_t len = strlen(iface);
    for (const char *line = text; line != NULL && *line != '\0';) {
        while (*line == ' ') {
            line++;
        }
        if (strncmp(line, iface, len) == 0 && line[len] == ':') {
            int status;
            double link, level;
            if (sscanf(line + len + 1, "%4x %lf %lf", &status, &link, &level) != 3) {
                return -EINVAL;
            }
            *dbm = (int)level;
            return 0;
        }
        line = strchr(line, '\n');
        line = line != NULL ? line + 1 : NULL;
    }
    return -ENOENT;
}
