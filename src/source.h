#ifndef ALMANAC_SOURCE_H
#define ALMANAC_SOURCE_H

#include "data/lists.h"
#include "data/network.h"
#include "data/settings.h"
#include "data/system.h"
#include "data/today.h"
#include "data/update.h"
#include "data/weather.h"

#include <stddef.h>

int source_today(today_input_t *in);
int source_system(system_input_t *in);
int source_network(network_input_t *in);
int source_network_days(history_day_t *out, size_t max);

int source_upgrades(upgrade_t *out, size_t max);
int source_devices(device_t *out, size_t max);
int source_router_errors(router_error_t *out, size_t max);
int source_weather(weather_t *out);

int source_settings_load(settings_t *out, const char *const *keys, size_t key_count);
int source_settings_save(const settings_t *s, const char *const *keys, size_t key_count);

int source_update_request(void);
int source_update_status(update_status_t *out);

// Records what has to be sampled whichever page is showing; cheap when nothing changed.
void source_tick(void);
// Saves anything kept in memory, before the process exits.
void source_shutdown(void);

#endif
