#include "data/network.h"

#include <stdio.h>

#define DASH "\xe2\x80\x94"

const char *network_signal_word(int dbm)
{
    if (dbm >= -55) {
        return "Strong";
    }
    if (dbm >= -67) {
        return "Good";
    }
    if (dbm >= -75) {
        return "Fair";
    }
    return "Weak";
}

void network_format_rate(double bps, char *out, unsigned long n)
{
    if (bps < 0) {
        snprintf(out, n, DASH);
    } else if (bps >= 1e9) {
        snprintf(out, n, "%.1f Gb/s", bps / 1e9);
    } else if (bps >= 1e6) {
        snprintf(out, n, "%.1f Mb/s", bps / 1e6);
    } else {
        snprintf(out, n, "%.0f kb/s", bps / 1e3);
    }
}

static void format_count(int v, const char *one, const char *many, char *out, size_t n)
{
    if (v < 0) {
        snprintf(out, n, DASH);
    } else {
        snprintf(out, n, "%d %s", v, v == 1 ? one : many);
    }
}

void network_format(const network_input_t *in, network_view_t *out)
{
    out->offline = in->online == 0;
    if (in->online < 0) {
        snprintf(out->headline, sizeof out->headline, "Checking");
        snprintf(out->note, sizeof out->note, "No result yet");
    } else if (in->online == 0) {
        snprintf(out->headline, sizeof out->headline, "Internet down");
        snprintf(out->note, sizeof out->note, "No reply from 1.1.1.1");
    } else {
        struct tm t;
        localtime_r(&in->checked, &t);
        char at[8];
        strftime(at, sizeof at, "%H:%M", &t);
        snprintf(out->headline, sizeof out->headline, "Internet up");
        snprintf(out->note, sizeof out->note, "%d ms to 1.1.1.1 \xc2\xb7 checked %s",
                 in->latency_ms, at);
    }

    if (in->signal_dbm == NETWORK_UNKNOWN) {
        snprintf(out->signal, sizeof out->signal, DASH);
    } else {
        snprintf(out->signal, sizeof out->signal, "%s \xc2\xb7 \xe2\x88\x92%d dBm",
                 network_signal_word(in->signal_dbm), -in->signal_dbm);
    }

    format_count(in->devices, "device", "devices", out->devices, sizeof out->devices);
    format_count(in->router_errors, "error", "errors", out->errors, sizeof out->errors);
    out->errors_alert = in->router_errors > 0;

    char down[24], up[24];
    network_format_rate(in->down_bps, down, sizeof down);
    network_format_rate(in->up_bps, up, sizeof up);
    snprintf(out->throughput, sizeof out->throughput, "Down %s \xc2\xb7 Up %s", down, up);
}
