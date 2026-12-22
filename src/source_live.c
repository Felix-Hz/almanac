#include "source.h"

#include "data/proc.h"

#include <errno.h>
#include <stdio.h>
#include <unistd.h>

enum { READ_MAX = 4096, HISTORY_STEP_S = 20 };

static int read_text(const char *path, char *buf, size_t n)
{
    FILE *f = fopen(path, "re");
    if (f == NULL) {
        return -errno;
    }
    size_t got = fread(buf, 1, n - 1, f);
    int err = ferror(f) ? -EIO : 0;
    fclose(f);
    buf[got] = '\0';
    return err;
}

static long read_uptime(void)
{
    char buf[64];
    double up;
    if (read_text("/proc/uptime", buf, sizeof buf) != 0 || sscanf(buf, "%lf", &up) != 1) {
        return -1;
    }
    return (long)up;
}

int source_today(today_input_t *in)
{
    *in = (today_input_t){.now = time(NULL), .uptime_s = read_uptime(), .upgraded = -1};
    return in->now == (time_t)-1 ? -errno : 0;
}

static struct {
    double samples[SYSTEM_HISTORY_MAX];
    size_t count;
    time_t last;
} history;

static void history_push(double temp, time_t now)
{
    if (history.count > 0 && now - history.last < HISTORY_STEP_S) {
        return;
    }
    if (history.count == SYSTEM_HISTORY_MAX) {
        for (size_t i = 1; i < SYSTEM_HISTORY_MAX; i++) {
            history.samples[i - 1] = history.samples[i];
        }
        history.count--;
    }
    history.samples[history.count++] = temp;
    history.last = now;
}

int source_system(system_input_t *in)
{
    char buf[READ_MAX];
    *in = (system_input_t){.cores = (int)sysconf(_SC_NPROCESSORS_ONLN)};

    int err = read_text("/sys/class/thermal/thermal_zone0/temp", buf, sizeof buf);
    if (err == 0) {
        err = proc_parse_temp(buf, &in->temp_c);
    }
    if (err == 0 && (err = read_text("/proc/loadavg", buf, sizeof buf)) == 0) {
        err = proc_parse_loadavg(buf, &in->load1);
    }
    long total = 0, available = 0;
    if (err == 0 && (err = read_text("/proc/meminfo", buf, sizeof buf)) == 0) {
        err = proc_parse_meminfo(buf, &total, &available);
    }
    if (err != 0) {
        return err;
    }
    in->mem_total_kb = total;
    in->mem_used_kb = total - available;

    if (read_text("/sys/devices/platform/soc/soc:firmware/get_throttled", buf, sizeof buf) == 0) {
        proc_parse_throttled(buf, &in->undervoltage_now, &in->undervoltage_since_boot);
    }

    history_push(in->temp_c, time(NULL));
    for (size_t i = 0; i < history.count; i++) {
        in->temp_history[i] = history.samples[i];
    }
    in->history_count = history.count;
    in->history_span_min = (double)(history.count - 1) * (double)HISTORY_STEP_S / 60.0;
    return 0;
}

int source_network(network_input_t *in)
{
    *in = (network_input_t){.online = NETWORK_UNKNOWN, .signal_dbm = NETWORK_UNKNOWN,
                            .devices = NETWORK_UNKNOWN, .router_errors = NETWORK_UNKNOWN,
                            .down_bps = -1, .up_bps = -1};
    char buf[READ_MAX];
    if (read_text("/proc/net/wireless", buf, sizeof buf) == 0) {
        proc_parse_wireless(buf, "wlan0", &in->signal_dbm);
    }
    return 0;
}

int source_upgrades(upgrade_t *out, size_t max)
{
    (void)out;
    (void)max;
    return 0;
}

int source_devices(device_t *out, size_t max)
{
    (void)out;
    (void)max;
    return 0;
}

int source_router_errors(router_error_t *out, size_t max)
{
    (void)out;
    (void)max;
    return 0;
}
