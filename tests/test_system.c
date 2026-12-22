#include "check.h"
#include "data/system.h"

int main(void)
{
    system_input_t in = {.temp_c = 47.2, .temp_history = {45.8, 46.5}, .history_count = 2,
                         .history_span_min = 10, .load1 = 0.08, .cores = 4,
                         .mem_used_kb = 176L * 1024, .mem_total_kb = 904L * 1024};
    system_view_t v;
    system_format(&in, &v);
    CHECK_STR(v.temp, "47.2");
    CHECK_STR(v.temp_note, "Up 1.4 \xc2\xb0" "C in 10 min");
    CHECK_STR(v.load, "0.08");
    CHECK_STR(v.load_note, "1 min avg \xc2\xb7 4 cores");
    CHECK_STR(v.mem, "176");
    CHECK_STR(v.mem_note, "of 904 MB \xc2\xb7 19%");
    CHECK(v.mem_percent == 19);
    CHECK_STR(v.power, "OK");
    CHECK_STR(v.power_note, "No undervoltage since boot");
    CHECK(!v.power_alert);

    in.history_count = 1;
    in.undervoltage_now = true;
    system_format(&in, &v);
    CHECK_STR(v.temp_note, "Warming up");
    CHECK_STR(v.power, "Low");
    CHECK(v.power_alert);

    in.history_count = 2;
    in.temp_history[0] = 47.0;
    in.undervoltage_now = false;
    in.undervoltage_since_boot = true;
    system_format(&in, &v);
    CHECK_STR(v.temp_note, "Steady over 10 min");
    CHECK_STR(v.power_note, "Undervoltage earlier");

    in.mem_total_kb = 0;
    system_format(&in, &v);
    CHECK(v.mem_percent == 0);

    return CHECK_DONE();
}
