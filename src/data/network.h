#ifndef ALMANAC_DATA_NETWORK_H
#define ALMANAC_DATA_NETWORK_H

#include "data/history.h"

#include <stdbool.h>
#include <time.h>

enum { NETWORK_UNKNOWN = -1 };

typedef struct {
    int online;
    int latency_ms;
    time_t checked;
    int devices;
    int weakest_dbm;
    int router_errors;
    double down_bps, up_bps;
    // Latest router speed test: negative when none, 0 when it failed.
    double speed_bps;
    time_t speed_at;
    bool speed_testing;
    // Over the last 7 days, negative when there is no data yet.
    double week_speed_bps, week_peak_bps;
} network_input_t;

typedef struct {
    char headline[24];
    char note[48];
    char wifi[48];
    char errors[24];
    char speed[48];
    char speed_week[32];
    char traffic[64];
    char traffic_week[32];
    bool offline, errors_alert;
} network_view_t;

typedef struct {
    char day[12];
    char speed[16];
    char slowest[16];
    char peak[16];
    char used[16];
} network_day_row_t;

const char *network_signal_word(int dbm);
void network_format_rate(double bps, char *out, unsigned long n);
void network_format(const network_input_t *in, network_view_t *out);
void network_format_day(const history_day_t *d, bool today, network_day_row_t *out);

#endif
