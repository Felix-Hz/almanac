#include "check.h"
#include "data/history.h"

#include <stdlib.h>

static history_t h, back;
static char text[HISTORY_TEXT_MAX];

int main(void)
{
    setenv("TZ", "Pacific/Auckland", 1);
    tzset();
    // 2026-12-23 12:00 NZDT, a Wednesday
    const time_t now = 1797980400;
    enum { HOUR = 3600, DAY = 86400 };

    history_span_t w = history_week(&h, now);
    CHECK(w.speed_avg < 0 && w.speed_min < 0 && w.peak_down == 0 && w.rx == 0);

    // Traffic: bytes add up per hour, the peak is the fastest 30 s sample.
    history_traffic(&h, now - 60, now - 30, 30000000ULL, 3000000ULL);
    history_traffic(&h, now - 30, now, 150000000ULL, 750000ULL);
    // A long gap still counts its bytes, but its average rate is not a peak.
    history_traffic(&h, now - 1200, now - 60, 10000000000ULL, 0);
    // Out of order or unknown start times are ignored.
    history_traffic(&h, now, now - 30, 1, 1);
    history_traffic(&h, 0, now, 1, 1);
    w = history_week(&h, now);
    CHECK(w.rx == 10180000000ULL && w.tx == 3750000ULL);
    CHECK(w.peak_down > 39.9e6 && w.peak_down < 40.1e6);

    // Speed: average and slowest across the week; a failed test (0) is not counted.
    history_speed(&h, now - 2 * DAY, 560e6);
    history_speed(&h, now - 1 * DAY, 500e6);
    history_speed(&h, now - 1 * DAY + 60, 540e6);
    history_speed(&h, now, 0);
    // The same result seen again, or an older one, is not counted twice.
    history_speed(&h, now, 999e6);
    history_speed(&h, now - 1 * DAY, 999e6);
    w = history_week(&h, now);
    CHECK(w.speed_count == 3 && w.speed_avg > 533e6 && w.speed_avg < 534e6);
    CHECK(w.speed_min == 500e6);

    // A sample older than the hour already in its slot is dropped, so a clock step back can't
    // wipe the current hour.
    history_traffic(&h, now - 7 * DAY - 30, now - 7 * DAY, 5, 5);
    w = history_week(&h, now);
    CHECK(w.speed_count == 3 && w.rx == 10180000000ULL);
    // A week on, the slot is reused and starts empty.
    history_t later = h;
    history_traffic(&later, now + 7 * DAY - 30, now + 7 * DAY, 1000, 0);
    w = history_week(&later, now + 7 * DAY);
    CHECK(w.rx == 1000 && w.speed_count == 0);

    // Days are local dates, newest first, with every day present even when empty.
    history_day_t days[HISTORY_DAYS];
    CHECK(history_days(&h, now, days, HISTORY_DAYS) == HISTORY_DAYS);
    CHECK(days[0].year == 2026 && days[0].month == 12 && days[0].day == 23 && days[0].wday == 3);
    CHECK(days[0].span.rx == 10180000000ULL && days[0].span.speed_count == 0);
    CHECK(days[0].span.speed_avg < 0);
    CHECK(days[1].day == 22 && days[1].span.speed_count == 2 && days[1].span.speed_min == 500e6);
    CHECK(days[2].day == 21 && days[2].span.speed_avg == 560e6);
    CHECK(days[6].day == 17 && days[6].span.speed_count == 0 && days[6].span.rx == 0);
    CHECK(history_days(&h, now, days, 3) == 3);

    // Midnight splits days by local time, not UTC.
    history_t m = {0};
    history_speed(&m, 1797937200 - 1, 200e6);
    history_speed(&m, 1797937200, 300e6);
    CHECK(history_days(&m, now, days, HISTORY_DAYS) == HISTORY_DAYS);
    CHECK(days[0].span.speed_avg == 300e6 && days[1].span.speed_avg == 200e6);

    // The saved file reads back to the same week, and only the last seven days are written.
    int len = history_write(&h, now, text, sizeof text);
    CHECK(len > 0);
    history_parse(text, &back);
    history_span_t a = history_week(&h, now), b = history_week(&back, now);
    CHECK(a.rx == b.rx && a.tx == b.tx && a.speed_count == b.speed_count);
    CHECK(a.speed_min == b.speed_min && a.peak_down > b.peak_down - 1 &&
          a.peak_down < b.peak_down + 1);
    CHECK(back.last_speed == now);
    CHECK(history_write(&h, now, text, 30) < 0);

    // A full week of hours fits the buffer.
    history_t full = {0};
    for (int i = 0; i < HISTORY_HOURS; i++) {
        time_t t = now - (time_t)(HISTORY_HOURS - 1 - i) * HOUR;
        history_traffic(&full, t - 30, t, 99999999999ULL, 99999999999ULL);
        history_speed(&full, t, 999999999.0);
    }
    CHECK(history_write(&full, now, text, sizeof text) > 0);
    CHECK(history_week(&full, now).speed_count == HISTORY_HOURS);

    // A damaged or foreign file loads as empty history, and bad lines are skipped.
    history_parse("rotate=30\n", &back);
    CHECK(history_week(&back, now).rx == 0);
    history_parse(NULL, &back);
    CHECK(history_week(&back, now).rx == 0);
    history_parse("almanac-history 1\nh 499439 5 6 0 0 0 0 0\nh -3 5 6 0 0 0 0 0\nh 499439 x\n"
                  "h 499438 7 8 0 0 0 0 -1\nh 499437 1 1 0 0 0 0 0",
                  &back);
    w = history_week(&back, now);
    CHECK(w.rx == 5 && w.tx == 6);
    return CHECK_DONE();
}
