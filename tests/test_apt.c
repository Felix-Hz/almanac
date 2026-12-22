#include "check.h"
#include "data/apt.h"

#include <stdlib.h>

static const char history[] =
    "\n"
    "Start-Date: 2026-12-10  04:31:02\n"
    "Commandline: /usr/bin/unattended-upgrade\n"
    "Upgrade: tar:arm64 (1.35+dfsg-3.1, 1.35+dfsg-3.1+deb13u1)\n"
    "End-Date: 2026-12-10  04:31:09\n"
    "\n"
    "Start-Date: 2026-12-22  19:37:34\n"
    "Commandline: apt-get -y full-upgrade\n"
    "Install: linux-image-6.18.65:arm64 (1:6.18.65-1, automatic)\n"
    "Upgrade: sudo:arm64 (1.9.16p2-3+deb13u5, 1.9.16p2-3+deb13u8), curl:arm64 (8.14.1-2, "
    "8.14.1-2+deb13u1)\n"
    "End-Date: 2026-12-22  19:38:01\n"
    "\n"
    "Start-Date: 2026-12-23  04:30:12\n"
    "Upgrade: curl:arm64 (8.14.1-2+deb13u1, 8.14.1-2+deb13u2)\n"
    "End-Date: 2026-12-23  04:30:20\n";

static apt_history_t run(time_t since, size_t chunk, upgrade_t *out, size_t max)
{
    apt_history_t s;
    apt_history_init(&s, since, out, max);
    size_t n = sizeof history - 1;
    for (size_t off = 0; off < n; off += chunk) {
        apt_history_feed(&s, history + off, off + chunk < n ? chunk : n - off);
    }
    apt_history_finish(&s);
    return s;
}

int main(void)
{
    setenv("TZ", "Pacific/Auckland", 1);
    tzset();
    const time_t since = 1797326460;

    upgrade_t out[8];
    for (size_t chunk = 1; chunk <= sizeof history; chunk++) {
        apt_history_t s = run(since, chunk, out, 8);
        CHECK(s.total == 2 && s.count == 2);
    }

    apt_history_t s = run(since, 64, out, 8);
    CHECK_STR(out[0].name, "sudo");
    CHECK_STR(out[0].from, "1.9.16p2-3+deb13u5");
    CHECK_STR(out[0].to, "1.9.16p2-3+deb13u8");
    CHECK_STR(out[1].name, "curl");
    CHECK_STR(out[1].from, "8.14.1-2");
    CHECK_STR(out[1].to, "8.14.1-2+deb13u2");

    s = run(0, 64, out, 8);
    CHECK(s.total == 3);
    CHECK_STR(out[0].name, "tar");

    s = run(0, 64, out, 1);
    CHECK(s.total >= 3 && s.count == 1);

    char longline[600] = "Start-Date: 2026-12-22  19:37:34\nUpgrade: ";
    size_t len = strlen(longline);
    memset(longline + len, 'x', 400);
    strcpy(longline + len + 400, ":arm64 (1, 2)\n");
    apt_history_init(&s, 0, out, 8);
    apt_history_feed(&s, longline, strlen(longline));
    apt_history_finish(&s);
    CHECK(s.total == 0);

    return CHECK_DONE();
}
