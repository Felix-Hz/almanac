#include "check.h"
#include "data/weather.h"

static const char CSV[] =
    "latitude,longitude,elevation,utc_offset_seconds,timezone,timezone_abbreviation\n"
    "-36.871704,174.78947,35.0,46800,Pacific/Auckland,GMT+13\n"
    "\n"
    "time,temperature_2m (\xc2\xb0""C),weather_code (wmo code)\n"
    "2026-12-23T08:45,18.5,3\n"
    "\n"
    "time,weather_code (wmo code),temperature_2m_max (\xc2\xb0""C),temperature_2m_min "
    "(\xc2\xb0""C),precipitation_probability_max (%)\n"
    "2026-12-23,3,23.3,14.7,0\n"
    "2026-12-24,45,21.2,13.5,0\n"
    "2026-12-25,3,22.6,16.8,6\n"
    "2026-12-26,3,26.5,17.6,8\n"
    "2026-12-27,1,22.9,18.2,12\n"
    "2026-12-28,3,23.3,17.9,24\n"
    "2026-12-29,80,24.5,18.1,53\n"
    "2026-12-30,80,24.5,18.1,53\n";

int main(void)
{
    weather_t w;
    CHECK(weather_parse_csv(CSV, &w) == 0);
    CHECK(w.has_current && w.code == 3 && w.temp_c > 18.4 && w.temp_c < 18.6);
    CHECK(w.day_count == WEATHER_DAYS);
    CHECK(w.days[6].year == 2026 && w.days[6].month == 12 && w.days[6].day == 29);
    CHECK(w.days[6].code == 80 && w.days[6].rain_pct == 53);
    // The metadata row has six numbers too; it must not be read as a day.
    CHECK(w.days[0].day == 23);

    weather_view_t v;
    weather_format(&w, &v);
    CHECK(v.available && v.kind == WX_CLOUD);
    CHECK_STR(v.temp, "19\xc2\xb0");
    CHECK_STR(v.word, "Cloudy");
    CHECK_STR(v.range, "23\xc2\xb0 / 15\xc2\xb0 \xc2\xb7 0% rain");

    weather_row_t r;
    weather_format_day(&w.days[0], true, &r);
    CHECK_STR(r.day, "Today");
    weather_format_day(&w.days[1], false, &r);
    CHECK_STR(r.day, "Thu 24");
    CHECK_STR(r.word, "Fog");
    weather_format_day(&w.days[6], false, &r);
    CHECK_STR(r.day, "Tue 29");
    CHECK_STR(r.word, "Showers");
    CHECK_STR(r.high, "25\xc2\xb0");
    CHECK_STR(r.rain, "53%");

    // A missing rain chance and Windows line endings still parse.
    CHECK(weather_parse_csv("time,weather_code (wmo code),temperature_2m_max (C)\r\n"
                            "2027-01-01,61,-0.4,-3.6,\r\n",
                            &w) == 0);
    CHECK(!w.has_current && w.day_count == 1 && w.days[0].rain_pct == WEATHER_UNKNOWN);
    weather_format_day(&w.days[0], false, &r);
    CHECK_STR(r.day, "Fri 1");
    CHECK_STR(r.high, "0\xc2\xb0");
    CHECK_STR(r.low, "-4\xc2\xb0");
    CHECK_STR(r.rain, "\xe2\x80\x94");

    weather_format(&w, &v);
    CHECK(!v.available);
    CHECK_STR(v.word, "No forecast");

    // An error page or a changed field order is refused rather than misread.
    CHECK(weather_parse_csv("{\"error\":true}", &w) != 0);
    CHECK(weather_parse_csv("time,temperature_2m_max (C),weather_code (wmo code)\n"
                            "2026-12-23,3,23.3,14.7,0\n",
                            &w) != 0);
    CHECK(weather_parse_csv(NULL, &w) != 0);

    CHECK(weather_kind(0) == WX_CLEAR && weather_kind(2) == WX_PARTLY);
    CHECK(weather_kind(48) == WX_FOG && weather_kind(65) == WX_RAIN);
    CHECK(weather_kind(75) == WX_SNOW && weather_kind(99) == WX_STORM);
    CHECK(weather_kind(42) == WX_UNKNOWN);
    CHECK_STR(weather_word(1), "Mostly clear");
    CHECK_STR(weather_word(95), "Thunderstorms");
    return CHECK_DONE();
}
