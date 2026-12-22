#ifndef ALMANAC_DATA_SYSTEM_H
#define ALMANAC_DATA_SYSTEM_H

#include <stdbool.h>
#include <stddef.h>

enum { SYSTEM_HISTORY_MAX = 32 };

typedef struct {
    double temp_c;
    double temp_history[SYSTEM_HISTORY_MAX];
    size_t history_count;
    double history_span_min;
    double load1;
    int cores;
    long mem_used_kb, mem_total_kb;
    bool undervoltage_now, undervoltage_since_boot;
} system_input_t;

typedef struct {
    char temp[12];
    char temp_note[40];
    char load[12];
    char load_note[40];
    char mem[24];
    char mem_note[48];
    int mem_percent;
    char power[8];
    char power_note[40];
    bool power_alert;
} system_view_t;

void system_format(const system_input_t *in, system_view_t *out);

#endif
