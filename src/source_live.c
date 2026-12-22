#include "source.h"

#include <errno.h>
#include <stdio.h>

static long read_uptime(void)
{
    FILE *f = fopen("/proc/uptime", "re");
    if (f == NULL) {
        return -1;
    }
    double up = -1;
    int ok = fscanf(f, "%lf", &up);
    fclose(f);
    return ok == 1 ? (long)up : -1;
}

int source_today(today_input_t *in)
{
    *in = (today_input_t){.now = time(NULL), .uptime_s = read_uptime(), .upgraded = -1};
    return in->now == (time_t)-1 ? -errno : 0;
}
