#include "check.h"
#include "data/network.h"

#include <stdlib.h>

int main(void)
{
    setenv("TZ", "Pacific/Auckland", 1);
    tzset();

    network_input_t in = {.online = 1, .latency_ms = 9, .checked = 1797932460, .devices = 9,
                          .weakest_dbm = -74, .router_errors = 3, .down_bps = 12.4e6,
                          .up_bps = 1.2e6, .speed_bps = 567.4e6, .speed_at = 1797932460,
                          .week_speed_bps = 540.2e6, .week_peak_bps = 380e6};
    network_view_t v;
    network_format(&in, &v);
    CHECK_STR(v.headline, "Internet up");
    CHECK_STR(v.note, "9 ms to 1.1.1.1 \xc2\xb7 checked 22:41");
    CHECK_STR(v.wifi, "9 devices \xc2\xb7 weakest \xe2\x88\x92" "74 dBm");
    CHECK_STR(v.errors, "3 errors");
    CHECK(v.errors_alert && !v.offline);
    CHECK_STR(v.traffic, "Down 12.4 Mb/s \xc2\xb7 Up 1.2 Mb/s");
    CHECK_STR(v.speed, "567 Mb/s \xc2\xb7 22:41");
    CHECK_STR(v.speed_week, "7-day avg 540");
    CHECK_STR(v.traffic_week, "7-day peak 380");

    // A test in progress, a failed one, and none yet.
    in.speed_testing = true;
    network_format(&in, &v);
    CHECK_STR(v.speed, "Testing now");
    in.speed_testing = false;
    in.speed_bps = 0;
    network_format(&in, &v);
    CHECK_STR(v.speed, "Test failed \xc2\xb7 22:41");

    in = (network_input_t){.online = NETWORK_UNKNOWN, .devices = NETWORK_UNKNOWN,
                           .weakest_dbm = NETWORK_UNKNOWN, .router_errors = 0, .down_bps = -1,
                           .up_bps = 640e3, .speed_bps = -1, .week_speed_bps = -1,
                           .week_peak_bps = 4.25e6};
    network_format(&in, &v);
    CHECK_STR(v.headline, "Checking");
    CHECK_STR(v.wifi, "\xe2\x80\x94");
    CHECK_STR(v.errors, "0 errors");
    CHECK(!v.errors_alert);
    CHECK_STR(v.traffic, "Down \xe2\x80\x94 \xc2\xb7 Up 640 kb/s");
    CHECK_STR(v.speed, "No test yet");
    CHECK_STR(v.speed_week, "");
    CHECK_STR(v.traffic_week, "7-day peak 4.2");

    in.online = 0;
    in.devices = 1;
    network_format(&in, &v);
    CHECK_STR(v.headline, "Internet down");
    CHECK_STR(v.wifi, "1 device");
    CHECK(v.offline);

    // A day in the 7-day table, and one with nothing recorded.
    history_day_t d = {.year = 2026, .month = 12, .day = 22, .wday = 2,
                       .span = {.rx = 11800000000ULL, .tx = 600000000ULL, .peak_down = 380e6,
                                .speed_avg = 540e6, .speed_min = 498e6, .speed_count = 4}};
    network_day_row_t row;
    network_format_day(&d, false, &row);
    CHECK_STR(row.day, "Tue 22");
    CHECK_STR(row.speed, "540 Mb/s");
    CHECK_STR(row.slowest, "498 Mb/s");
    CHECK_STR(row.peak, "380 Mb/s");
    CHECK_STR(row.used, "12.4 GB");
    d.span = (history_span_t){.speed_avg = -1, .speed_min = -1};
    network_format_day(&d, true, &row);
    CHECK_STR(row.day, "Today");
    CHECK_STR(row.speed, "\xe2\x80\x94");
    CHECK_STR(row.peak, "\xe2\x80\x94");
    CHECK_STR(row.used, "\xe2\x80\x94");

    CHECK_STR(network_signal_word(-60), "Good");
    CHECK_STR(network_signal_word(-70), "Fair");
    CHECK_STR(network_signal_word(-80), "Weak");
    return CHECK_DONE();
}
