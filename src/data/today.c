#include "data/today.h"

#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static int iso_weeks_in_year(int year)
{
    struct tm dec28 = {.tm_year = year - 1900, .tm_mon = 11, .tm_mday = 28, .tm_hour = 12,
                       .tm_isdst = -1};
    mktime(&dec28);
    char buf[4];
    strftime(buf, sizeof buf, "%V", &dec28);
    return buf[0] == '5' && buf[1] == '3' ? 53 : 52;
}

static void format_uptime(long s, char *out, size_t n)
{
    long min = s / 60, h = min / 60, d = h / 24;
    if (d >= 2) {
        snprintf(out, n, "%ld d", d);
    } else if (h >= 1) {
        snprintf(out, n, "%ld h %ld min", h, min % 60);
    } else {
        snprintf(out, n, "%ld min", min);
    }
}

static void format_zone(const struct tm *t, char *out, size_t n)
{
    enum { MAX_OFFSET_MIN = 18 * 60 };
    long raw = t->tm_gmtoff / 60;
    char sign = raw < 0 ? '-' : '+';
    int off = (int)(raw < 0 ? -raw : raw);
    off = off > MAX_OFFSET_MIN ? MAX_OFFSET_MIN : off;
    char name[8] = "";
    strftime(name, sizeof name, "%Z", t);
    bool letters = name[0] != '\0';
    for (const char *c = name; *c != '\0'; c++) {
        letters = letters && isalpha((unsigned char)*c);
    }
    char utc[24];
    if (off % 60 != 0) {
        snprintf(utc, sizeof utc, "UTC%c%d:%02d", sign, off / 60, off % 60);
    } else {
        snprintf(utc, sizeof utc, "UTC%c%d", sign, off / 60);
    }
    if (letters && strcmp(name, "UTC") != 0) {
        snprintf(out, n, "%s \xc2\xb7 %s", name, utc);
    } else {
        snprintf(out, n, "%s", utc);
    }
}

void today_format(const today_input_t *in, today_view_t *out)
{
    struct tm t;
    localtime_r(&in->now, &t);

    strftime(out->time, sizeof out->time, "%H:%M", &t);

    char weekday[12], month[12];
    strftime(weekday, sizeof weekday, "%A", &t);
    strftime(month, sizeof month, "%B", &t);
    snprintf(out->date, sizeof out->date, "%s %d %s", weekday, t.tm_mday, month);

    format_zone(&t, out->zone, sizeof out->zone);

    char week[4];
    strftime(week, sizeof week, "%V", &t);
    int iso_year = t.tm_year + 1900;
    if (t.tm_mon == 0 && week[0] == '5') {
        iso_year--;
    }
    snprintf(out->week, sizeof out->week, "%d of %d", (week[0] - '0') * 10 + (week[1] - '0'),
             iso_weeks_in_year(iso_year));

    if (in->upgraded < 0) {
        snprintf(out->upgraded, sizeof out->upgraded, "Unknown");
    } else {
        snprintf(out->upgraded, sizeof out->upgraded, "%d pkg%s", in->upgraded,
                 in->upgraded == 1 ? "" : "s");
    }

    format_uptime(in->uptime_s, out->uptime, sizeof out->uptime);
}
