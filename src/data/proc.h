#ifndef ALMANAC_DATA_PROC_H
#define ALMANAC_DATA_PROC_H

#include <stdbool.h>

int proc_parse_meminfo(const char *text, long *total_kb, long *available_kb);
int proc_parse_loadavg(const char *text, double *load1);
int proc_parse_temp(const char *text, double *celsius);
int proc_parse_throttled(const char *text, bool *now, bool *since_boot);
int proc_parse_wireless(const char *text, const char *iface, int *dbm);

#endif
