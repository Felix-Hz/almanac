#ifndef ALMANAC_DATA_NETWORK_H
#define ALMANAC_DATA_NETWORK_H

#include <stdbool.h>
#include <time.h>

enum { NETWORK_UNKNOWN = -1 };

typedef struct {
    int online;
    int latency_ms;
    time_t checked;
    int signal_dbm;
    int devices;
    int router_errors;
    double down_bps, up_bps;
} network_input_t;

typedef struct {
    char headline[24];
    char note[48];
    char signal[48];
    char devices[24];
    char errors[24];
    char throughput[64];
    bool offline, errors_alert;
} network_view_t;

const char *network_signal_word(int dbm);
void network_format_rate(double bps, char *out, unsigned long n);
void network_format(const network_input_t *in, network_view_t *out);

#endif
