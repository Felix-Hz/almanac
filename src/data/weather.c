#include "data/weather.h"

#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#define DEG "\xc2\xb0"

static const char CURRENT_HEADER[] = "time,temperature_2m (";
static const char DAILY_HEADER[] = "time,weather_code (wmo code),temperature_2m_max (";

typedef enum { SECTION_NONE, SECTION_CURRENT, SECTION_DAILY } section_t;

static void parse_row(const char *line, section_t section, weather_t *out)
{
    double a, b;
    int code, y, m, d, rain, used = 0;
    if (section == SECTION_CURRENT && sscanf(line, "%*[^,],%lf,%d", &a, &code) == 2) {
        out->has_current = true;
        out->temp_c = a;
        out->code = code;
    } else if (section == SECTION_DAILY && out->day_count < WEATHER_DAYS &&
               sscanf(line, "%d-%d-%d,%d,%lf,%lf,%n", &y, &m, &d, &code, &a, &b, &used) == 6 &&
               used > 0) {
        if (sscanf(line + used, "%d", &rain) != 1) {
            rain = WEATHER_UNKNOWN;
        }
        out->days[out->day_count++] = (weather_day_t){y, m, d, code, a, b, rain};
    }
}

int weather_parse_csv(const char *text, weather_t *out)
{
    *out = (weather_t){.code = WEATHER_UNKNOWN};
    if (text == NULL) {
        return -EINVAL;
    }
    section_t section = SECTION_NONE;
    char line[192];
    for (const char *p = text; *p != '\0';) {
        size_t len = strcspn(p, "\r\n");
        if (len < sizeof line) {
            memcpy(line, p, len);
            line[len] = '\0';
            if (len == 0) {
                section = SECTION_NONE;
            } else if (strncmp(line, CURRENT_HEADER, sizeof CURRENT_HEADER - 1) == 0) {
                section = SECTION_CURRENT;
            } else if (strncmp(line, DAILY_HEADER, sizeof DAILY_HEADER - 1) == 0) {
                section = SECTION_DAILY;
            } else {
                parse_row(line, section, out);
            }
        }
        p += len;
        p += *p == '\r';
        p += *p == '\n';
    }
    return out->has_current || out->day_count > 0 ? 0 : -EINVAL;
}

weather_kind_t weather_kind(int code)
{
    if (code == 0 || code == 1) {
        return WX_CLEAR;
    }
    if (code == 2) {
        return WX_PARTLY;
    }
    if (code == 3) {
        return WX_CLOUD;
    }
    if (code == 45 || code == 48) {
        return WX_FOG;
    }
    if ((code >= 51 && code <= 67) || (code >= 80 && code <= 82)) {
        return WX_RAIN;
    }
    if ((code >= 71 && code <= 77) || code == 85 || code == 86) {
        return WX_SNOW;
    }
    if (code >= 95 && code <= 99) {
        return WX_STORM;
    }
    return WX_UNKNOWN;
}

const char *weather_word(int code)
{
    if (code == 0) {
        return "Clear";
    }
    if (code == 1) {
        return "Mostly clear";
    }
    if (code >= 51 && code <= 57) {
        return "Drizzle";
    }
    if (code >= 80 && code <= 82) {
        return "Showers";
    }
    if (code == 85 || code == 86) {
        return "Snow showers";
    }
    static const char *const words[] = {
        [WX_PARTLY] = "Partly cloudy", [WX_CLOUD] = "Cloudy", [WX_FOG] = "Fog",
        [WX_RAIN] = "Rain",            [WX_SNOW] = "Snow",    [WX_STORM] = "Thunderstorms",
    };
    weather_kind_t k = weather_kind(code);
    return k == WX_UNKNOWN || k == WX_CLEAR ? "\xe2\x80\x94" : words[k];
}

static int whole(double c)
{
    return (int)lround(c);
}

void weather_format(const weather_t *w, weather_view_t *out)
{
    *out = (weather_view_t){.kind = WX_UNKNOWN};
    if (w == NULL || !w->has_current) {
        snprintf(out->temp, sizeof out->temp, "\xe2\x80\x94");
        snprintf(out->word, sizeof out->word, "No forecast");
        return;
    }
    out->available = true;
    out->kind = weather_kind(w->code);
    snprintf(out->temp, sizeof out->temp, "%d" DEG, whole(w->temp_c));
    snprintf(out->word, sizeof out->word, "%s", weather_word(w->code));
    if (w->day_count > 0) {
        const weather_day_t *d = &w->days[0];
        if (d->rain_pct >= 0) {
            snprintf(out->range, sizeof out->range, "%d" DEG " / %d" DEG " \xc2\xb7 %d%% rain",
                     whole(d->max_c), whole(d->min_c), d->rain_pct);
        } else {
            snprintf(out->range, sizeof out->range, "%d" DEG " / %d" DEG, whole(d->max_c),
                     whole(d->min_c));
        }
    }
}

static int weekday(int y, int m, int d)
{
    static const int t[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    if (m < 1 || m > 12) {
        return 0;
    }
    y -= m < 3;
    return (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7;
}

void weather_format_day(const weather_day_t *d, bool first, weather_row_t *out)
{
    static const char *const names[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
    if (first) {
        snprintf(out->day, sizeof out->day, "Today");
    } else {
        snprintf(out->day, sizeof out->day, "%s %d", names[weekday(d->year, d->month, d->day)],
                 d->day);
    }
    snprintf(out->word, sizeof out->word, "%s", weather_word(d->code));
    snprintf(out->high, sizeof out->high, "%d" DEG, whole(d->max_c));
    snprintf(out->low, sizeof out->low, "%d" DEG, whole(d->min_c));
    if (d->rain_pct >= 0) {
        snprintf(out->rain, sizeof out->rain, "%d%%", d->rain_pct);
    } else {
        snprintf(out->rain, sizeof out->rain, "\xe2\x80\x94");
    }
}
