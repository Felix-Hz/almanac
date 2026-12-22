#include "data/history.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>

enum { HOUR_S = 3600, PEAK_SPAN_MAX_S = 120 };

static const char HEADER[] = "almanac-history 1\n";

static long hour_of(time_t t)
{
    return (long)(t / HOUR_S);
}

// NULL when the slot already holds a later hour.
static history_hour_t *slot(history_t *h, long hour)
{
    history_hour_t *s = &h->slots[hour % HISTORY_HOURS];
    if (s->hour > hour) {
        return NULL;
    }
    if (s->hour != hour) {
        *s = (history_hour_t){.hour = hour};
    }
    return s;
}

static bool in_week(const history_hour_t *s, long now_hour)
{
    return s->hour > 0 && s->hour <= now_hour && s->hour > now_hour - HISTORY_HOURS;
}

void history_traffic(history_t *h, time_t t0, time_t t1, unsigned long long rx,
                     unsigned long long tx)
{
    if (t1 <= t0 || t0 <= 0) {
        return;
    }
    history_hour_t *s = slot(h, hour_of(t1));
    if (s == NULL) {
        return;
    }
    s->rx += rx;
    s->tx += tx;
    // Over a long gap the rate is an average, which would hide the peak it is compared with.
    if (t1 - t0 <= PEAK_SPAN_MAX_S) {
        double secs = (double)(t1 - t0);
        double down = (double)rx * 8 / secs, up = (double)tx * 8 / secs;
        s->peak_down = down > s->peak_down ? down : s->peak_down;
        s->peak_up = up > s->peak_up ? up : s->peak_up;
    }
}

void history_speed(history_t *h, time_t at, double bps)
{
    // The feed repeats the last result until the next test, so each is counted once.
    if (at <= h->last_speed) {
        return;
    }
    h->last_speed = at;
    if (bps <= 0) {
        return;
    }
    history_hour_t *s = slot(h, hour_of(at));
    if (s == NULL) {
        return;
    }
    s->speed_min = s->speed_count == 0 || bps < s->speed_min ? bps : s->speed_min;
    s->speed_sum += bps;
    s->speed_count++;
}

static void span_add(history_span_t *a, const history_hour_t *s, double *speed_sum)
{
    a->rx += s->rx;
    a->tx += s->tx;
    a->peak_down = s->peak_down > a->peak_down ? s->peak_down : a->peak_down;
    if (s->speed_count > 0) {
        a->speed_min =
            a->speed_count == 0 || s->speed_min < a->speed_min ? s->speed_min : a->speed_min;
        a->speed_count += s->speed_count;
        *speed_sum += s->speed_sum;
    }
}

static void span_finish(history_span_t *a, double speed_sum)
{
    a->speed_avg = a->speed_count > 0 ? speed_sum / a->speed_count : -1;
    a->speed_min = a->speed_count > 0 ? a->speed_min : -1;
}

history_span_t history_week(const history_t *h, time_t now)
{
    history_span_t a = {0};
    double sum = 0;
    for (size_t i = 0; i < HISTORY_HOURS; i++) {
        if (in_week(&h->slots[i], hour_of(now))) {
            span_add(&a, &h->slots[i], &sum);
        }
    }
    span_finish(&a, sum);
    return a;
}

size_t history_days(const history_t *h, time_t now, history_day_t *out, size_t max)
{
    size_t n = max < HISTORY_DAYS ? max : HISTORY_DAYS;
    double sums[HISTORY_DAYS] = {0};
    struct tm today;
    localtime_r(&now, &today);
    for (size_t d = 0; d < n; d++) {
        struct tm t = {.tm_year = today.tm_year, .tm_mon = today.tm_mon,
                       .tm_mday = today.tm_mday - (int)d, .tm_hour = 12, .tm_isdst = -1};
        mktime(&t);
        out[d] = (history_day_t){.year = t.tm_year + 1900, .month = t.tm_mon + 1,
                                 .day = t.tm_mday, .wday = t.tm_wday};
    }
    for (size_t i = 0; i < HISTORY_HOURS; i++) {
        const history_hour_t *s = &h->slots[i];
        if (!in_week(s, hour_of(now))) {
            continue;
        }
        time_t at = (time_t)s->hour * HOUR_S;
        struct tm t;
        localtime_r(&at, &t);
        for (size_t d = 0; d < n; d++) {
            if (out[d].year == t.tm_year + 1900 && out[d].month == t.tm_mon + 1 &&
                out[d].day == t.tm_mday) {
                span_add(&out[d].span, s, &sums[d]);
                break;
            }
        }
    }
    for (size_t d = 0; d < n; d++) {
        span_finish(&out[d].span, sums[d]);
    }
    return n;
}

int history_write(const history_t *h, time_t now, char *out, size_t n)
{
    int used = snprintf(out, n, "%ss %lld\n", HEADER, (long long)h->last_speed);
    for (size_t i = 0; i < HISTORY_HOURS && used >= 0 && (size_t)used < n; i++) {
        const history_hour_t *s = &h->slots[i];
        if (in_week(s, hour_of(now))) {
            used += snprintf(out + used, n - (size_t)used, "h %ld %llu %llu %.0f %.0f %.0f %.0f %d\n",
                             s->hour, s->rx, s->tx, s->peak_down, s->peak_up, s->speed_sum,
                             s->speed_min, s->speed_count);
        }
    }
    return used >= 0 && (size_t)used < n ? used : -ENOSPC;
}

void history_parse(const char *text, history_t *out)
{
    memset(out, 0, sizeof *out);
    if (text == NULL || strncmp(text, HEADER, sizeof HEADER - 1) != 0) {
        return;
    }
    for (const char *p = text + sizeof HEADER - 1; *p != '\0';) {
        history_hour_t s;
        char tail;
        long long last;
        if (sscanf(p, "s %lld%c", &last, &tail) == 2 && tail == '\n' && last >= 0) {
            out->last_speed = (time_t)last;
        }
        int got = sscanf(p, "h %ld %llu %llu %lf %lf %lf %lf %d%c", &s.hour, &s.rx, &s.tx,
                         &s.peak_down, &s.peak_up, &s.speed_sum, &s.speed_min, &s.speed_count,
                         &tail);
        if (got == 9 && tail == '\n' && s.hour > 0 && s.speed_count >= 0 && s.peak_down >= 0 &&
            s.peak_up >= 0 && s.speed_sum >= 0) {
            out->slots[s.hour % HISTORY_HOURS] = s;
        }
        p += strcspn(p, "\n");
        p += *p == '\n';
    }
}
