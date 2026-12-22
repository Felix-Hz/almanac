#include "check.h"
#include "data/network.h"

#include <stdlib.h>

int main(void)
{
    setenv("TZ", "Pacific/Auckland", 1);
    tzset();

    network_input_t in = {.online = 1, .latency_ms = 9, .checked = 1797932460, .signal_dbm = -54,
                          .devices = 9, .router_errors = 3, .down_bps = 12.4e6, .up_bps = 1.2e6};
    network_view_t v;
    network_format(&in, &v);
    CHECK_STR(v.headline, "Internet up");
    CHECK_STR(v.note, "9 ms to 1.1.1.1 \xc2\xb7 checked 22:41");
    CHECK_STR(v.signal, "Strong \xc2\xb7 \xe2\x88\x92" "54 dBm");
    CHECK_STR(v.devices, "9 devices");
    CHECK_STR(v.errors, "3 errors");
    CHECK(v.errors_alert && !v.offline);
    CHECK_STR(v.throughput, "Down 12.4 Mb/s \xc2\xb7 Up 1.2 Mb/s");

    in = (network_input_t){.online = NETWORK_UNKNOWN, .signal_dbm = NETWORK_UNKNOWN,
                           .devices = 1, .router_errors = 0, .down_bps = -1, .up_bps = 640e3};
    network_format(&in, &v);
    CHECK_STR(v.headline, "Checking");
    CHECK_STR(v.signal, "\xe2\x80\x94");
    CHECK_STR(v.devices, "1 device");
    CHECK_STR(v.errors, "0 errors");
    CHECK(!v.errors_alert);
    CHECK_STR(v.throughput, "Down \xe2\x80\x94 \xc2\xb7 Up 640 kb/s");

    in.online = 0;
    network_format(&in, &v);
    CHECK_STR(v.headline, "Internet down");
    CHECK(v.offline);

    CHECK_STR(network_signal_word(-60), "Good");
    CHECK_STR(network_signal_word(-70), "Fair");
    CHECK_STR(network_signal_word(-80), "Weak");

    return CHECK_DONE();
}
