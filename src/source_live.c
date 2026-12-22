#include "source.h"

#include "data/apt.h"
#include "data/feed.h"
#include "data/history.h"
#include "data/settings.h"
#include "data/weather.h"
#include "data/proc.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

enum {
    READ_MAX = 4096,
    HISTORY_STEP_S = 20,
    UPGRADE_WINDOW_S = 7 * 24 * 3600,
    UPGRADE_RECHECK_S = 3600,
    FEED_MAX = 16384,
    ALIASES_MAX = 4096,
    FEED_STALE_S = 180,
    WEATHER_MAX = 8192,
    WEATHER_STALE_S = 3 * 3600,
    UPDATE_STATUS_MAX = 128,
};

static int read_text(const char *path, char *buf, size_t n);

#define RUN_DIR "/run/almanac/"
#define FEED_PATH RUN_DIR "feed"
#define WEATHER_PATH RUN_DIR "weather"
#define UPDATE_STATUS_PATH RUN_DIR "update"
#define STATE_DIR "/var/lib/almanac/"
#define SETTINGS_PATH STATE_DIR "settings"
#define UPDATE_REQUEST_PATH STATE_DIR "update-request"
#define HISTORY_PATH STATE_DIR "history"
#define ALIASES_PATH "/etc/almanac/devices.conf"

static struct {
    feed_t now;
    time_t mtime;
    bool valid;
    double down_bps, up_bps;
} feed;

static struct {
    history_t week;
    bool loaded;
    long saved_hour;
} net_history;

static int write_atomic(const char *path, const char *text, size_t len);

static void history_load(void)
{
    if (net_history.loaded) {
        return;
    }
    static char text[HISTORY_TEXT_MAX];
    history_parse(read_text(HISTORY_PATH, text, sizeof text) == 0 ? text : NULL, &net_history.week);
    net_history.loaded = true;
    net_history.saved_hour = (long)(time(NULL) / 3600);
}

static void history_save(void)
{
    static char text[HISTORY_TEXT_MAX];
    time_t now = time(NULL);
    int len = history_write(&net_history.week, now, text, sizeof text);
    if (len > 0 && write_atomic(HISTORY_PATH, text, (size_t)len) == 0) {
        net_history.saved_hour = (long)(now / 3600);
    }
}

// The router's speed test fills the line for a few seconds; that is not the house's traffic.
static bool speed_test_during(const feed_t *f, time_t from, time_t to)
{
    return f->has_speed && f->speed_start <= to && (f->speed_end == 0 || f->speed_end >= from);
}

// Returns 1 when the file changed since *mtime, 0 when unchanged, negative when missing or stale.
static int fetched_changed(const char *path, time_t max_age_s, time_t *mtime)
{
    struct stat st;
    if (stat(path, &st) != 0 || time(NULL) - st.st_mtime > max_age_s) {
        return -1;
    }
    if (st.st_mtime == *mtime) {
        return 0;
    }
    *mtime = st.st_mtime;
    return 1;
}

static void feed_refresh(void)
{
    time_t seen = feed.valid ? feed.mtime : 0;
    int changed = fetched_changed(FEED_PATH, FEED_STALE_S, &seen);
    if (changed <= 0) {
        feed.valid = feed.valid && changed == 0;
        return;
    }
    static char text[FEED_MAX], aliases[ALIASES_MAX];
    static feed_t next;
    const char *names = read_text(ALIASES_PATH, aliases, sizeof aliases) == 0 ? aliases : NULL;
    if (read_text(FEED_PATH, text, sizeof text) != 0 || feed_parse(text, names, &next) != 0) {
        feed.valid = false;
        return;
    }
    history_load();
    bool paired = feed.valid && feed.now.has_wan && next.has_wan &&
                  next.rx_bytes >= feed.now.rx_bytes && next.tx_bytes >= feed.now.tx_bytes;
    double dt = (double)(next.time - feed.now.time);
    // During a test the rate from before it stays on screen.
    bool testing = speed_test_during(&next, feed.now.time, next.time);
    if (paired && !testing) {
        feed.down_bps = feed_rate(feed.now.rx_bytes, next.rx_bytes, dt);
        feed.up_bps = feed_rate(feed.now.tx_bytes, next.tx_bytes, dt);
        history_traffic(&net_history.week, feed.now.time, next.time, next.rx_bytes - feed.now.rx_bytes,
                        next.tx_bytes - feed.now.tx_bytes);
    } else if (!paired) {
        feed.down_bps = feed.up_bps = -1;
    }
    if (next.has_speed && next.speed_end > 0) {
        history_speed(&net_history.week, next.speed_end, next.speed_bps);
    }
    if ((long)(next.time / 3600) != net_history.saved_hour) {
        history_save();
    }
    feed.now = next;
    feed.mtime = seen;
    feed.valid = true;
}

static struct {
    weather_t now;
    time_t mtime;
    bool valid;
} weather;

int source_weather(weather_t *out)
{
    time_t seen = weather.valid ? weather.mtime : 0;
    int changed = fetched_changed(WEATHER_PATH, WEATHER_STALE_S, &seen);
    if (changed > 0) {
        static char text[WEATHER_MAX];
        weather.valid = read_text(WEATHER_PATH, text, sizeof text) == 0 &&
                        weather_parse_csv(text, &weather.now) == 0;
        weather.mtime = seen;
    } else if (changed < 0) {
        weather.valid = false;
    }
    if (!weather.valid) {
        *out = (weather_t){.code = WEATHER_UNKNOWN};
        return -1;
    }
    *out = weather.now;
    return 0;
}

int source_settings_load(settings_t *out, const char *const *keys, size_t key_count)
{
    char text[SETTINGS_TEXT_MAX];
    int err = read_text(SETTINGS_PATH, text, sizeof text);
    settings_parse(err == 0 ? text : NULL, keys, key_count, out);
    return err;
}

static int write_atomic(const char *path, const char *text, size_t len)
{
    char tmp[64];
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    FILE *f = fopen(tmp, "we");
    if (f == NULL) {
        return -errno;
    }
    bool ok = fwrite(text, 1, len, f) == len && fflush(f) == 0 && fsync(fileno(f)) == 0;
    ok = fclose(f) == 0 && ok;
    if (!ok || rename(tmp, path) != 0) {
        int err = -errno;
        unlink(tmp);
        return err != 0 ? err : -EIO;
    }
    return 0;
}

int source_settings_save(const settings_t *s, const char *const *keys, size_t key_count)
{
    char text[SETTINGS_TEXT_MAX];
    int len = settings_write(s, keys, key_count, text, sizeof text);
    return len < 0 ? len : write_atomic(SETTINGS_PATH, text, (size_t)len);
}

void source_tick(void)
{
    feed_refresh();
}

void source_shutdown(void)
{
    if (net_history.loaded) {
        history_save();
    }
}

// almanac-update.path starts the root updater when this file is closed after a write.
int source_update_request(void)
{
    int fd = open(UPDATE_REQUEST_PATH, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0600);
    if (fd < 0) {
        return -errno;
    }
    char text[24];
    int len = snprintf(text, sizeof text, "%lld\n", (long long)time(NULL));
    int err = write(fd, text, (size_t)len) == len ? 0 : -EIO;
    if (close(fd) != 0 && err == 0) {
        err = -errno;
    }
    return err;
}

int source_update_status(update_status_t *out)
{
    static update_status_t last;
    static time_t mtime;
    static off_t size;
    struct stat st;
    if (stat(UPDATE_STATUS_PATH, &st) != 0) {
        *out = last = (update_status_t){.state = UPDATE_NONE};
        mtime = 0;
        return -1;
    }
    if (st.st_mtime != mtime || st.st_size != size) {
        char text[UPDATE_STATUS_MAX];
        if (read_text(UPDATE_STATUS_PATH, text, sizeof text) != 0 ||
            update_status_parse(text, &last) != 0) {
            last = (update_status_t){.state = UPDATE_NONE};
        }
        mtime = st.st_mtime;
        size = st.st_size;
    }
    *out = last;
    return last.state == UPDATE_NONE ? -1 : 0;
}

#define APT_HISTORY "/var/log/apt/history.log"

static struct {
    upgrade_t list[UPGRADES_MAX];
    size_t count;
    int total;
    time_t mtime, computed;
    off_t size;
    bool valid;
} upgrades;

static void upgrades_refresh(time_t now)
{
    struct stat st;
    if (stat(APT_HISTORY, &st) != 0) {
        upgrades.valid = errno == ENOENT;
        upgrades.count = 0;
        upgrades.total = 0;
        return;
    }
    if (upgrades.valid && st.st_mtime == upgrades.mtime && st.st_size == upgrades.size &&
        now - upgrades.computed < UPGRADE_RECHECK_S) {
        return;
    }
    FILE *f = fopen(APT_HISTORY, "re");
    if (f == NULL) {
        upgrades.valid = false;
        return;
    }
    apt_history_t parser;
    apt_history_init(&parser, now - UPGRADE_WINDOW_S, upgrades.list, UPGRADES_MAX);
    char buf[READ_MAX];
    size_t n;
    while ((n = fread(buf, 1, sizeof buf, f)) > 0) {
        apt_history_feed(&parser, buf, n);
    }
    apt_history_finish(&parser);
    upgrades.valid = !ferror(f);
    fclose(f);
    upgrades.count = parser.count;
    upgrades.total = parser.total;
    upgrades.mtime = st.st_mtime;
    upgrades.size = st.st_size;
    upgrades.computed = now;
}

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
    time_t now = time(NULL);
    if (now == (time_t)-1) {
        return -errno;
    }
    upgrades_refresh(now);
    *in = (today_input_t){.now = now,
                          .uptime_s = read_uptime(),
                          .upgraded = upgrades.valid ? upgrades.total : -1};
    return 0;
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
    *in = (network_input_t){.online = NETWORK_UNKNOWN, .devices = NETWORK_UNKNOWN,
                            .weakest_dbm = NETWORK_UNKNOWN, .router_errors = NETWORK_UNKNOWN,
                            .down_bps = -1, .up_bps = -1, .speed_bps = -1,
                            .week_speed_bps = -1, .week_peak_bps = -1};
    feed_refresh();
    if (feed.valid) {
        const feed_t *f = &feed.now;
        in->online = f->online;
        in->latency_ms = f->latency_ms;
        in->checked = f->time;
        in->devices = (int)f->device_count;
        for (size_t i = 0; i < f->device_count; i++) {
            int dbm = f->devices[i].signal_dbm;
            in->weakest_dbm = i == 0 || dbm < in->weakest_dbm ? dbm : in->weakest_dbm;
        }
        in->router_errors = (int)f->error_count;
        in->down_bps = feed.down_bps;
        in->up_bps = feed.up_bps;
        in->speed_testing = f->has_speed && f->speed_end == 0;
        in->speed_bps = f->has_speed && f->speed_end > 0 ? f->speed_bps : -1;
        in->speed_at = f->speed_end;
    }
    if (net_history.loaded) {
        history_span_t week = history_week(&net_history.week, time(NULL));
        in->week_speed_bps = week.speed_avg;
        in->week_peak_bps = week.peak_down > 0 ? week.peak_down : -1;
    }
    return 0;
}

int source_network_days(history_day_t *out, size_t max)
{
    feed_refresh();
    history_load();
    return (int)history_days(&net_history.week, time(NULL), out, max);
}

int source_upgrades(upgrade_t *out, size_t max)
{
    upgrades_refresh(time(NULL));
    size_t n = upgrades.count < max ? upgrades.count : max;
    memcpy(out, upgrades.list, n * sizeof *out);
    return (int)n;
}

int source_devices(device_t *out, size_t max)
{
    feed_refresh();
    size_t n = !feed.valid ? 0 : feed.now.device_count < max ? feed.now.device_count : max;
    memcpy(out, feed.now.devices, n * sizeof *out);
    return (int)n;
}

int source_router_errors(router_error_t *out, size_t max)
{
    feed_refresh();
    size_t n = !feed.valid ? 0 : feed.now.error_count < max ? feed.now.error_count : max;
    memcpy(out, feed.now.errors, n * sizeof *out);
    return (int)n;
}
