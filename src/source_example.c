#include "source.h"

enum { EXAMPLE_NOW = 1797932460, EXAMPLE_UPTIME_S = 31 * 60, EXAMPLE_UPGRADED = 14 };

int source_today(today_input_t *in)
{
    *in = (today_input_t){.now = EXAMPLE_NOW, .uptime_s = EXAMPLE_UPTIME_S,
                          .upgraded = EXAMPLE_UPGRADED};
    return 0;
}
