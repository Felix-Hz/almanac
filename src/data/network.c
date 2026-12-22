#include "data/network.h"

#include <stdio.h>
#include <string.h>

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
    } else if (bps >= 100e6) {
        snprintf(out, n, "%.0f Mb/s", bps / 1e6);
    } else if (bps >= 1e6) {
        snprintf(out, n, "%.1f Mb/s", bps / 1e6);
    } else {
        snprintf(out, n, "%.0f kb/s", bps / 1e3);
    }
}

// A bare Mb/s figure for the 7-day columns, where the unit is in the label.
static void format_mbps(double bps, char *out, size_t n)
{
    if (bps < 0) {
        snprintf(out, n, DASH);
    } else {
        snprintf(out, n, bps >= 10e6 ? "%.0f" : "%.1f", bps / 1e6);
    }
}

static void format_bytes(unsigned long long b, char *out, size_t n)
{
    if (b >= 1000000000ULL) {
        snprintf(out, n, "%.1f GB", (double)b / 1e9);
    } else {
        snprintf(out, n, "%.0f MB", (double)b / 1e6);
    }
}

static void format_clock(time_t t, char *out, size_t n)
{
    struct tm tm;
    localtime_r(&t, &tm);
    strftime(out, n, "%H:%M", &tm);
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
        char at[8];
        format_clock(in->checked, at, sizeof at);
        snprintf(out->headline, sizeof out->headline, "Internet up");
        snprintf(out->note, sizeof out->note, "%d ms to 1.1.1.1 \xc2\xb7 checked %s",
                 in->latency_ms, at);
    }

    format_count(in->devices, "device", "devices", out->wifi, sizeof out->wifi);
    if (in->devices > 0 && in->weakest_dbm != NETWORK_UNKNOWN && in->weakest_dbm < 0) {
        size_t used = strlen(out->wifi);
        snprintf(out->wifi + used, sizeof out->wifi - used, " \xc2\xb7 weakest \xe2\x88\x92%d dBm",
                 -in->weakest_dbm);
    }
    format_count(in->router_errors, "error", "errors", out->errors, sizeof out->errors);
    out->errors_alert = in->router_errors > 0;

    char down[24], up[24];
    network_format_rate(in->down_bps, down, sizeof down);
    network_format_rate(in->up_bps, up, sizeof up);
    snprintf(out->traffic, sizeof out->traffic, "Down %s \xc2\xb7 Up %s", down, up);

    char at[8], rate[24];
    format_clock(in->speed_at, at, sizeof at);
    network_format_rate(in->speed_bps, rate, sizeof rate);
    if (in->speed_testing) {
        snprintf(out->speed, sizeof out->speed, "Testing now");
    } else if (in->speed_bps < 0) {
        snprintf(out->speed, sizeof out->speed, "No test yet");
    } else if (in->speed_bps == 0) {
        snprintf(out->speed, sizeof out->speed, "Test failed \xc2\xb7 %s", at);
    } else {
        snprintf(out->speed, sizeof out->speed, "%s \xc2\xb7 %s", rate, at);
    }

    char week[16];
    out->speed_week[0] = out->traffic_week[0] = '\0';
    if (in->week_speed_bps > 0) {
        format_mbps(in->week_speed_bps, week, sizeof week);
        snprintf(out->speed_week, sizeof out->speed_week, "7-day avg %s", week);
    }
    if (in->week_peak_bps > 0) {
        format_mbps(in->week_peak_bps, week, sizeof week);
        snprintf(out->traffic_week, sizeof out->traffic_week, "7-day peak %s", week);
    }
}

void network_format_day(const history_day_t *d, bool today, network_day_row_t *out)
{
    static const char *const names[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
    if (today) {
        snprintf(out->day, sizeof out->day, "Today");
    } else {
        snprintf(out->day, sizeof out->day, "%s %d", names[d->wday % 7], d->day);
    }
    network_format_rate(d->span.speed_avg, out->speed, sizeof out->speed);
    network_format_rate(d->span.speed_min, out->slowest, sizeof out->slowest);
    bool traffic = d->span.rx + d->span.tx > 0;
    network_format_rate(traffic ? d->span.peak_down : -1, out->peak, sizeof out->peak);
    if (traffic) {
        format_bytes(d->span.rx + d->span.tx, out->used, sizeof out->used);
    } else {
        snprintf(out->used, sizeof out->used, DASH);
    }
}
