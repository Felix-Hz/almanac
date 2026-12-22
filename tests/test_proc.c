#include "check.h"
#include "data/proc.h"

#include <errno.h>

static const char meminfo[] = "MemTotal:         925744 kB\n"
                              "MemFree:          609212 kB\n"
                              "MemAvailable:     768092 kB\n"
                              "Buffers:           20212 kB\n";

static const char wireless[] =
    "Inter-| sta-|   Quality        |   Discarded packets               | Missed | WE\n"
    " face | tus | link level noise |  nwid  crypt   frag  retry   misc | beacon | 22\n"
    "  wlan0: 0000   56.  -54.  -256        0      0      0      0     12        0\n";

int main(void)
{
    long total = 0, avail = 0;
    CHECK(proc_parse_meminfo(meminfo, &total, &avail) == 0);
    CHECK(total == 925744 && avail == 768092);
    CHECK(proc_parse_meminfo("MemTotal: 1 kB\n", &total, &avail) == -ENOENT);

    double load = -1;
    CHECK(proc_parse_loadavg("0.08 0.13 0.13 1/113 9202\n", &load) == 0 && load == 0.08);
    CHECK(proc_parse_loadavg("", &load) == -EINVAL);

    double temp = 0;
    CHECK(proc_parse_temp("47236\n", &temp) == 0 && temp > 47.23 && temp < 47.24);
    CHECK(proc_parse_temp("x", &temp) == -EINVAL);

    bool now = true, seen = true;
    CHECK(proc_parse_throttled("0\n", &now, &seen) == 0 && !now && !seen);
    CHECK(proc_parse_throttled("50005\n", &now, &seen) == 0 && now && seen);
    CHECK(proc_parse_throttled("throttled=0x50000\n", &now, &seen) == 0 && !now && seen);

    int dbm = 0;
    CHECK(proc_parse_wireless(wireless, "wlan0", &dbm) == 0 && dbm == -54);
    CHECK(proc_parse_wireless(wireless, "wlan1", &dbm) == -ENOENT);
    CHECK(proc_parse_wireless("  wlan0: garbage\n", "wlan0", &dbm) == -EINVAL);

    return CHECK_DONE();
}
