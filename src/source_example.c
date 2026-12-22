#include "source.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

enum { EXAMPLE_NOW = 1797932460, EXAMPLE_UPTIME_S = 31 * 60 };

static const upgrade_t upgrades[] = {
    {"base-files", "13.8", "13.8+rpt1"},
    {"curl", "8.14.1-2", "8.14.1-2+deb13u1"},
    {"libcurl4t64", "8.14.1-2", "8.14.1-2+deb13u1"},
    {"libssl3t64", "3.5.1-1", "3.5.1-1+deb13u2"},
    {"linux-image-rpi-v8", "6.18.64-1", "6.18.65-1"},
    {"openssh-client", "1:10.0p1-7+deb13u3", "1:10.0p1-7+deb13u4"},
    {"openssh-server", "1:10.0p1-7+deb13u3", "1:10.0p1-7+deb13u4"},
    {"openssl", "3.5.1-1", "3.5.1-1+deb13u2"},
    {"raspi-firmware", "1.20251201", "1.20251215"},
    {"rpi-eeprom", "28.2-1", "28.3-1"},
    {"systemd", "257.9-1~deb13u1", "257.9-1~deb13u2"},
    {"tzdata", "2025b-4", "2025c-0+deb13u1"},
    {"tar", "1.35+dfsg-3.1", "1.35+dfsg-3.1+deb13u1"},
    {"wpasupplicant", "2:2.10-24", "2:2.10-24+deb13u1"},
};

static const device_t devices[] = {
    {"MacBook Air", "5 GHz", -41, "192.168.10.20"},
    {"Galaxy S23", "5 GHz", -55, "192.168.10.31"},
    {"pi3", "2.4 GHz", -45, "192.168.10.222"},
    {"Living room TV", "5 GHz", -43, "192.168.10.40"},
    {"Android phone", "5 GHz", -46, "192.168.10.33"},
    {"Espressif smart plug", "2.4 GHz", -40, "192.168.10.50"},
    {"Espressif smart plug", "2.4 GHz", -43, "192.168.10.51"},
    {"Unknown device \xc2\xb7 private address", "2.4 GHz", -42, "192.168.10.60"},
    {"Windows laptop", "2.4 GHz", -34, "192.168.10.21"},
};

static const router_error_t errors[] = {
    {"21:58", "hostapd: phy1-ap0: STA a6:xx deauthenticated due to inactivity"},
    {"19:12", "dnsmasq-dhcp: DHCPNAK(br-lan) 192.168.10.77 wrong address"},
    {"06:03", "kernel: mt7530 mdio-bus: port 4 link down"},
};

#define COPY(arr, out, max)                                                                        \
    do {                                                                                           \
        size_t n = sizeof(arr) / sizeof(arr)[0];                                                   \
        n = n < (max) ? n : (max);                                                                 \
        memcpy((out), (arr), n * sizeof(arr)[0]);                                                  \
        return (int)n;                                                                             \
    } while (0)

int source_today(today_input_t *in)
{
    *in = (today_input_t){.now = EXAMPLE_NOW,
                          .uptime_s = EXAMPLE_UPTIME_S,
                          .upgraded = (int)(sizeof upgrades / sizeof upgrades[0])};
    return 0;
}

int source_system(system_input_t *in)
{
    static const double history[] = {45.8, 45.9, 45.7, 46.0, 46.1, 45.9, 46.3, 46.4, 46.2,
                                     46.6, 46.5, 46.8, 46.7, 46.9, 47.0, 47.2};
    *in = (system_input_t){.temp_c = 47.2, .history_span_min = 10, .load1 = 0.08, .cores = 4,
                           .mem_used_kb = 176L * 1024, .mem_total_kb = 904L * 1024};
    in->history_count = sizeof history / sizeof history[0];
    memcpy(in->temp_history, history, sizeof history);
    return 0;
}

int source_network(network_input_t *in)
{
    *in = (network_input_t){.online = 1, .latency_ms = 9, .checked = EXAMPLE_NOW, .devices = 9,
                            .weakest_dbm = -74, .router_errors = 3, .down_bps = 12.4e6,
                            .up_bps = 1.2e6, .speed_bps = 567e6, .speed_at = EXAMPLE_NOW - 5400,
                            .week_speed_bps = 541e6, .week_peak_bps = 386e6};
    return 0;
}

int source_network_days(history_day_t *out, size_t max)
{
    static history_t week;
    if (week.last_speed == 0) {
        // Six hours apart, four tests a day, with evenings busier than mornings.
        for (int i = 7 * 4 - 1; i >= 0; i--) {
            time_t at = EXAMPLE_NOW - (time_t)i * 6 * 3600;
            history_speed(&week, at, 520e6 + (double)((i * 37) % 60) * 1e6);
            unsigned long long rx = 200000000ULL + (unsigned long long)(i * 7 % 5) * 300000000ULL;
            history_traffic(&week, at - 30, at, rx, 25000000ULL);
        }
    }
    return (int)history_days(&week, EXAMPLE_NOW, out, max);
}

int source_upgrades(upgrade_t *out, size_t max)
{
    COPY(upgrades, out, max);
}

int source_devices(device_t *out, size_t max)
{
    COPY(devices, out, max);
}

int source_router_errors(router_error_t *out, size_t max)
{
    COPY(errors, out, max);
}

int source_weather(weather_t *out)
{
    *out = (weather_t){
        .has_current = true,
        .temp_c = 18.5,
        .code = 2,
        .day_count = 7,
        .days = {{2026, 12, 22, 2, 23.3, 14.7, 10},
                 {2026, 12, 23, 45, 21.2, 13.5, 0},
                 {2026, 12, 24, 3, 22.6, 16.8, 6},
                 {2026, 12, 25, 0, 26.5, 17.6, 0},
                 {2026, 12, 26, 61, 22.9, 18.2, 72},
                 {2026, 12, 27, 80, 23.3, 17.9, 45},
                 {2026, 12, 28, 95, 24.5, 18.1, 60}},
    };
    return 0;
}

enum { EXAMPLE_CHECK_READS = 3 };

static struct {
    update_status_t status;
    int reads;
} update = {.status = {.state = UPDATE_CURRENT, .tag = "v0.2.0"}};

int source_update_request(void)
{
    update.status = (update_status_t){.state = UPDATE_CHECKING, .at = time(NULL)};
    update.reads = 0;
    return 0;
}

int source_update_status(update_status_t *out)
{
    if (update.status.at == 0) {
        update.status.at = time(NULL) - 3600;
    }
    if (update.status.state == UPDATE_CHECKING && ++update.reads > EXAMPLE_CHECK_READS) {
        update.status =
            (update_status_t){.state = UPDATE_CURRENT, .at = time(NULL), .tag = "v0.2.0"};
    }
    *out = update.status;
    return 0;
}

void source_tick(void) {}

void source_shutdown(void) {}

static char settings_text[SETTINGS_TEXT_MAX];

int source_settings_load(settings_t *out, const char *const *keys, size_t key_count)
{
    settings_parse(settings_text, keys, key_count, out);
    return 0;
}

int source_settings_save(const settings_t *s, const char *const *keys, size_t key_count)
{
    return settings_write(s, keys, key_count, settings_text, sizeof settings_text) < 0 ? -1 : 0;
}
