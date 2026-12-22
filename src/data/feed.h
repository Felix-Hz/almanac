#ifndef ALMANAC_DATA_FEED_H
#define ALMANAC_DATA_FEED_H

#include "data/lists.h"

#include <stdbool.h>
#include <stddef.h>
#include <time.h>

typedef struct {
    time_t time;
    bool has_wan;
    unsigned long long rx_bytes, tx_bytes;
    int online;
    int latency_ms;
    bool has_speed;
    time_t speed_start, speed_end;
    double speed_bps;
    unsigned long long speed_bytes;
    device_t devices[DEVICES_MAX];
    size_t device_count;
    router_error_t errors[ROUTER_ERRORS_MAX];
    size_t error_count;
} feed_t;

int feed_parse(const char *text, const char *aliases, feed_t *out);
void feed_device_name(const char *mac, const char *host, const char *aliases, char *out,
                      size_t n);
double feed_rate(unsigned long long before, unsigned long long after, double seconds);

#endif
