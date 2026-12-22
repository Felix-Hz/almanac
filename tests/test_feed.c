#include "check.h"
#include "data/feed.h"
#include "data/network.h"

static const char FEED[] =
    "time 1797943851\n"
    "wan 8715650311 251727076\n"
    "online 3.859\n"
    "speed 1797943200 1797943207 567412345 412000000\n"
    "sta 2 AA:BB:CC:00:00:01 -42\n"
    "sta 5 3A:BB:CC:00:00:02 -61\n"
    "sta 5 AA:BB:CC:00:00:03 -70\n"
    "sta 2 AA:BB:CC:00:00:04 -80\n"
    "lease AA:BB:CC:00:00:01 192.168.10.114 Galaxy-S24_Ultra\n"
    "lease 3A:BB:CC:00:00:02 192.168.10.219 *\n"
    "lease AA:BB:CC:00:00:03 192.168.10.30 printer.lan\n"
    "lease AA:BB:CC:00:00:09 192.168.10.99 gone-away\n"
    "err 22:15 kernel: [ 2.278739] OF: Bad cell count\n"
    "err 22:16 procd: Got unexpected signal 1\n"
    "bogus line\n"
    "sta 2 not-a-mac -40\n";

static const char ALIASES[] = "# mac name\naa:bb:cc:00:00:04 Kitchen speaker\n";

int main(void)
{
    feed_t f;
    CHECK(feed_parse(FEED, ALIASES, &f) == 0);
    CHECK(f.time == 1797943851);
    CHECK(f.has_wan && f.rx_bytes == 8715650311ULL && f.tx_bytes == 251727076ULL);
    CHECK(f.online == 1 && f.latency_ms == 4);
    CHECK(f.has_speed && f.speed_start == 1797943200 && f.speed_end == 1797943207);
    CHECK(f.speed_bps == 567412345.0 && f.speed_bytes == 412000000ULL);

    // A test in progress has no end yet; one that ends before it starts is not believed.
    feed_t s;
    CHECK(feed_parse("time 1\nspeed 1797943200 0 0 0\n", NULL, &s) == 0);
    CHECK(s.has_speed && s.speed_end == 0);
    CHECK(feed_parse("time 1\nspeed 1797943200 1797943100 5 5\n", NULL, &s) == 0 && !s.has_speed);
    CHECK(feed_parse("time 1\nspeed 0 0 0 0\n", NULL, &s) == 0 && !s.has_speed);

    // Only associated stations count; leases outlive the connection.
    CHECK(f.device_count == 4);
    CHECK_STR(f.devices[0].name, "Galaxy S24 Ultra");
    CHECK_STR(f.devices[0].band, "2.4 GHz");
    CHECK_STR(f.devices[0].ip, "192.168.10.114");
    CHECK(f.devices[0].signal_dbm == -42);
    CHECK_STR(f.devices[1].name, "Private device \xc2\xb7 00:02");
    CHECK_STR(f.devices[1].band, "5 GHz");
    CHECK_STR(f.devices[2].name, "printer");
    CHECK_STR(f.devices[3].name, "Kitchen speaker");
    CHECK_STR(f.devices[3].ip, "");

    CHECK(f.error_count == 2);
    CHECK_STR(f.errors[1].time, "22:16");
    CHECK_STR(f.errors[1].text, "procd: Got unexpected signal 1");

    CHECK(feed_parse("time 5\nonline -\n", NULL, &f) == 0);
    CHECK(f.online == 0 && f.latency_ms == NETWORK_UNKNOWN && !f.has_wan && f.device_count == 0);
    CHECK(feed_parse("", NULL, &f) != 0);
    CHECK(feed_parse(NULL, NULL, &f) != 0);

    char name[40];
    feed_device_name("A8:BB:CC:00:00:05", "", NULL, name, sizeof name);
    CHECK_STR(name, "Unknown device \xc2\xb7 00:05");

    CHECK(feed_rate(1000, 2000, 2.0) == 4000.0);
    CHECK(feed_rate(2000, 1000, 2.0) < 0);
    CHECK(feed_rate(1000, 2000, 0) < 0);
    return CHECK_DONE();
}
