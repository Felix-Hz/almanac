#include "data/feed.h"

#include "data/network.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { LINE_MAX_LEN = 256, MAC_LEN = 17 };

static void copy_field(char *dst, size_t n, const char *src, size_t len)
{
    if (len >= n) {
        len = n - 1;
    }
    memcpy(dst, src, len);
    dst[len] = '\0';
}

static bool is_mac(const char *s)
{
    for (size_t i = 0; i < MAC_LEN; i++) {
        bool colon = i % 3 == 2;
        if (colon ? s[i] != ':' : !isxdigit((unsigned char)s[i])) {
            return false;
        }
    }
    return s[MAC_LEN] == '\0' || s[MAC_LEN] == ' ';
}

static bool alias_lookup(const char *aliases, const char *mac, char *out, size_t n)
{
    for (const char *line = aliases; line != NULL && *line != '\0';) {
        const char *end = strchr(line, '\n');
        size_t len = end != NULL ? (size_t)(end - line) : strlen(line);
        if (len > MAC_LEN + 1 && line[0] != '#' && strncasecmp(line, mac, MAC_LEN) == 0 &&
            line[MAC_LEN] == ' ') {
            copy_field(out, n, line + MAC_LEN + 1, len - MAC_LEN - 1);
            return true;
        }
        line = end != NULL ? end + 1 : NULL;
    }
    return false;
}

void feed_device_name(const char *mac, const char *host, const char *aliases, char *out, size_t n)
{
    if (alias_lookup(aliases, mac, out, n)) {
        return;
    }
    if (host != NULL && *host != '\0' && strcmp(host, "*") != 0) {
        size_t len = strcspn(host, ".");
        copy_field(out, n, host, len);
        for (char *c = out; *c != '\0'; c++) {
            *c = *c == '-' || *c == '_' ? ' ' : *c;
        }
        return;
    }
    unsigned first = (unsigned)strtoul(mac, NULL, 16);
    snprintf(out, n, "%s \xc2\xb7 %.5s", (first & 0x02u) != 0 ? "Private device" : "Unknown device",
             mac + 12);
}

double feed_rate(unsigned long long before, unsigned long long after, double seconds)
{
    if (seconds <= 0 || after < before) {
        return -1;
    }
    return (double)(after - before) * 8.0 / seconds;
}

typedef struct {
    char mac[MAC_LEN + 1];
    char ip[16];
    char host[64];
} lease_t;

static void parse_line(const char *line, feed_t *out, lease_t *leases, size_t *lease_count)
{
    char a[LINE_MAX_LEN], b[LINE_MAX_LEN], c[LINE_MAX_LEN];
    long long t;
    unsigned long long rx, tx;
    double ms;
    int dbm;
    long long start, end;
    double bps;
    if (sscanf(line, "time %lld", &t) == 1) {
        out->time = (time_t)t;
    } else if (sscanf(line, "wan %llu %llu", &rx, &tx) == 2) {
        out->rx_bytes = rx;
        out->tx_bytes = tx;
        out->has_wan = true;
    } else if (sscanf(line, "speed %lld %lld %lf %llu", &start, &end, &bps, &rx) == 4 &&
               start > 0 && (end == 0 || end >= start) && bps >= 0) {
        out->has_speed = true;
        out->speed_start = (time_t)start;
        out->speed_end = (time_t)end;
        out->speed_bps = bps;
        out->speed_bytes = rx;
    } else if (strncmp(line, "online ", 7) == 0) {
        bool up = sscanf(line + 7, "%lf", &ms) == 1;
        out->online = up ? 1 : 0;
        out->latency_ms = up ? (int)(ms + 0.5) : NETWORK_UNKNOWN;
    } else if (sscanf(line, "sta %7s %17s %d", a, b, &dbm) == 3 && is_mac(b) &&
               out->device_count < DEVICES_MAX) {
        device_t *d = &out->devices[out->device_count++];
        *d = (device_t){.signal_dbm = dbm};
        const char *band = strcmp(a, "2") == 0 ? "2.4 GHz" : strcmp(a, "5") == 0 ? "5 GHz" : "?";
        copy_field(d->band, sizeof d->band, band, strlen(band));
        copy_field(d->name, sizeof d->name, b, MAC_LEN);
    } else if (sscanf(line, "lease %17s %15s %63s", a, b, c) == 3 && is_mac(a) &&
               *lease_count < DEVICES_MAX) {
        lease_t *l = &leases[(*lease_count)++];
        copy_field(l->mac, sizeof l->mac, a, MAC_LEN);
        copy_field(l->ip, sizeof l->ip, b, strlen(b));
        copy_field(l->host, sizeof l->host, c, strlen(c));
    } else if (strncmp(line, "err ", 4) == 0 && strlen(line) > 10 &&
               out->error_count < ROUTER_ERRORS_MAX) {
        router_error_t *e = &out->errors[out->error_count++];
        copy_field(e->time, sizeof e->time, line + 4, 5);
        copy_field(e->text, sizeof e->text, line + 10, strlen(line + 10));
    }
}

int feed_parse(const char *text, const char *aliases, feed_t *out)
{
    static lease_t leases[DEVICES_MAX];
    size_t lease_count = 0;
    *out = (feed_t){.online = NETWORK_UNKNOWN, .latency_ms = NETWORK_UNKNOWN};
    if (text == NULL) {
        return -EINVAL;
    }
    char line[LINE_MAX_LEN];
    for (const char *p = text; *p != '\0';) {
        size_t len = strcspn(p, "\n");
        if (len < sizeof line) {
            memcpy(line, p, len);
            line[len] = '\0';
            parse_line(line, out, leases, &lease_count);
        }
        p += len;
        p += *p == '\n';
    }
    for (size_t i = 0; i < out->device_count; i++) {
        device_t *d = &out->devices[i];
        char mac[MAC_LEN + 1];
        memcpy(mac, d->name, sizeof mac);
        const char *host = NULL;
        for (size_t j = 0; j < lease_count; j++) {
            if (strcasecmp(leases[j].mac, mac) == 0) {
                host = leases[j].host;
                memcpy(d->ip, leases[j].ip, sizeof d->ip);
            }
        }
        feed_device_name(mac, host, aliases, d->name, sizeof d->name);
    }
    return out->time != 0 ? 0 : -EINVAL;
}
