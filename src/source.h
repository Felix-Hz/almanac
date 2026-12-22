#ifndef ALMANAC_SOURCE_H
#define ALMANAC_SOURCE_H

#include "data/lists.h"
#include "data/network.h"
#include "data/system.h"
#include "data/today.h"

#include <stddef.h>

int source_today(today_input_t *in);
int source_system(system_input_t *in);
int source_network(network_input_t *in);

int source_upgrades(upgrade_t *out, size_t max);
int source_devices(device_t *out, size_t max);
int source_router_errors(router_error_t *out, size_t max);

#endif
