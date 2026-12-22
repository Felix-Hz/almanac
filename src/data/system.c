#include "data/system.h"

#include <math.h>
#include <stdio.h>

static void format_trend(const system_input_t *in, char *out, size_t n)
{
    if (in->history_count < 2) {
        snprintf(out, n, "Warming up");
        return;
    }
    double delta = in->temp_c - in->temp_history[0];
    int span = (int)lround(in->history_span_min);
    if (fabs(delta) < 0.5) {
        snprintf(out, n, "Steady over %d min", span);
    } else {
        snprintf(out, n, "%s %.1f \xc2\xb0" "C in %d min", delta > 0 ? "Up" : "Down", fabs(delta),
                 span);
    }
}

void system_format(const system_input_t *in, system_view_t *out)
{
    snprintf(out->temp, sizeof out->temp, "%.1f", in->temp_c);
    format_trend(in, out->temp_note, sizeof out->temp_note);

    snprintf(out->load, sizeof out->load, "%.2f", in->load1);
    snprintf(out->load_note, sizeof out->load_note, "1 min avg \xc2\xb7 %d cores", in->cores);

    long used_mb = in->mem_used_kb / 1024, total_mb = in->mem_total_kb / 1024;
    out->mem_percent = in->mem_total_kb > 0 ? (int)(in->mem_used_kb * 100 / in->mem_total_kb) : 0;
    snprintf(out->mem, sizeof out->mem, "%ld", used_mb);
    snprintf(out->mem_note, sizeof out->mem_note, "of %ld MB \xc2\xb7 %d%%", total_mb,
             out->mem_percent);

    out->power_alert = in->undervoltage_now;
    if (in->undervoltage_now) {
        snprintf(out->power, sizeof out->power, "Low");
        snprintf(out->power_note, sizeof out->power_note, "Undervoltage now");
    } else {
        snprintf(out->power, sizeof out->power, "OK");
        snprintf(out->power_note, sizeof out->power_note, "%s",
                 in->undervoltage_since_boot ? "Undervoltage earlier" : "No undervoltage since boot");
    }
}
