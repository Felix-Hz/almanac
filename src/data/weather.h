#ifndef ALMANAC_DATA_WEATHER_H
#define ALMANAC_DATA_WEATHER_H

#include <stdbool.h>
#include <stddef.h>

enum { WEATHER_DAYS = 7, WEATHER_UNKNOWN = -1 };

typedef enum {
    WX_CLEAR,
    WX_PARTLY,
    WX_CLOUD,
    WX_FOG,
    WX_RAIN,
    WX_SNOW,
    WX_STORM,
    WX_UNKNOWN,
} weather_kind_t;

typedef struct {
    int year, month, day;
    int code;
    double max_c, min_c;
    int rain_pct;
} weather_day_t;

typedef struct {
    bool has_current;
    double temp_c;
    int code;
    weather_day_t days[WEATHER_DAYS];
    size_t day_count;
} weather_t;

typedef struct {
    bool available;
    weather_kind_t kind;
    char temp[16];
    char word[24];
    char range[48];
} weather_view_t;

typedef struct {
    char day[16];
    char word[24];
    char high[12];
    char low[12];
    char rain[16];
} weather_row_t;

int weather_parse_csv(const char *text, weather_t *out);
weather_kind_t weather_kind(int code);
const char *weather_word(int code);
void weather_format(const weather_t *w, weather_view_t *out);
void weather_format_day(const weather_day_t *d, bool first, weather_row_t *out);

#endif
