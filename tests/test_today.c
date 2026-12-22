#include "check.h"
#include "data/today.h"

#include <stdlib.h>

static today_view_t format(time_t now, long uptime_s, int upgraded)
{
    today_input_t in = {.now = now, .uptime_s = uptime_s, .upgraded = upgraded};
    today_view_t v;
    today_format(&in, &v);
    return v;
}

int main(void)
{
    setenv("TZ", "Pacific/Auckland", 1);
    tzset();

    today_view_t v = format(1797932460, 31 * 60, 14);
    CHECK_STR(v.time, "22:41");
    CHECK_STR(v.date, "Tuesday 22 December");
    CHECK_STR(v.zone, "NZDT \xc2\xb7 UTC+13");
    CHECK_STR(v.week, "52 of 53");
    CHECK_STR(v.upgraded, "14 pkgs");
    CHECK_STR(v.uptime, "31 min");

    v = format(1782900000, 3 * 3600 + 5 * 60, 1);
    CHECK_STR(v.zone, "NZST \xc2\xb7 UTC+12");
    CHECK_STR(v.upgraded, "1 pkg");
    CHECK_STR(v.uptime, "3 h 5 min");

    v = format(1798887600, 5 * 86400, -1);
    CHECK_STR(v.week, "53 of 53");
    CHECK_STR(v.upgraded, "Unknown");
    CHECK_STR(v.uptime, "5 d");

    v = format(1798974000, 0, 0);
    CHECK_STR(v.week, "1 of 52");
    CHECK_STR(v.upgraded, "0 pkgs");

    setenv("TZ", "<+0530>-5:30", 1);
    tzset();
    v = format(1797932460, 0, 0);
    CHECK_STR(v.zone, "UTC+5:30");

    setenv("TZ", "UTC", 1);
    tzset();
    v = format(1797932460, 0, 0);
    CHECK_STR(v.zone, "UTC+0");
    CHECK_STR(v.time, "09:41");

    return CHECK_DONE();
}
