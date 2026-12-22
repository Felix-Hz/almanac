#ifndef ALMANAC_DATA_LISTS_H
#define ALMANAC_DATA_LISTS_H

enum { UPGRADES_MAX = 64, DEVICES_MAX = 64, ROUTER_ERRORS_MAX = 32 };

typedef struct {
    char name[40];
    char from[32];
    char to[32];
} upgrade_t;

typedef struct {
    char name[40];
    char band[8];
    int signal_dbm;
    char ip[16];
} device_t;

typedef struct {
    char time[8];
    char text[96];
} router_error_t;

#endif
