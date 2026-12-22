#include "modal.h"
#include "page.h"
#include "platform/touch.h"
#include "source.h"
#include "shell.h"
#include "theme.h"

#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#ifndef ALMANAC_VERSION
#define ALMANAC_VERSION "dev"
#endif

enum { IDLE_MAX_MS = 50, SELFTEST_LINES = 20 };

static volatile sig_atomic_t stopping;

typedef struct {
    const char *fb;
    const char *touch;
    const char *touch_spec;
    lv_display_rotation_t rotation;
    bool selftest;
} options_t;

static void on_signal(int sig)
{
    (void)sig;
    stopping = 1;
}

static uint32_t tick_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint32_t)((uint64_t)ts.tv_sec * 1000u + (uint64_t)ts.tv_nsec / 1000000u);
}

static int usage(void)
{
    fprintf(stderr, "usage: almanac [--fb PATH] [--touch PATH] [--rotate 90|270] [--selftest]\n"
                    "       almanac --version\n"
                    "environment: ALMANAC_TOUCH=swap,invx,invy,debug\n");
    return 2;
}

static int parse_args(int argc, char **argv, options_t *o)
{
    *o = (options_t){
        .fb = "/dev/fb1",
        .touch = "/dev/input/by-path/platform-3f204000.spi-cs-1-event",
        .touch_spec = getenv("ALMANAC_TOUCH"),
        .rotation = LV_DISPLAY_ROTATION_90,
    };
    for (int i = 1; i < argc; i++) {
        const char *next = i + 1 < argc ? argv[i + 1] : NULL;
        if (strcmp(argv[i], "--selftest") == 0) {
            o->selftest = true;
        } else if (strcmp(argv[i], "--fb") == 0 && next != NULL) {
            o->fb = argv[++i];
        } else if (strcmp(argv[i], "--touch") == 0 && next != NULL) {
            o->touch = argv[++i];
        } else if (strcmp(argv[i], "--rotate") == 0 && next != NULL) {
            i++;
            if (strcmp(next, "90") == 0) {
                o->rotation = LV_DISPLAY_ROTATION_90;
            } else if (strcmp(next, "270") == 0) {
                o->rotation = LV_DISPLAY_ROTATION_270;
            } else {
                return -1;
            }
        } else {
            return -1;
        }
    }
    return 0;
}

static void selftest_flush(lv_display_t *disp, const lv_area_t *area, uint8_t *px)
{
    (void)area;
    (void)px;
    lv_display_flush_ready(disp);
}

static int selftest_sources(void)
{
    static upgrade_t upgrades[UPGRADES_MAX];
    today_input_t today;
    system_input_t system;
    network_input_t network;
    int failed = 0;
    if (source_today(&today) != 0) {
        fprintf(stderr, "selftest: today source failed\n");
        failed = 1;
    }
    if (source_system(&system) != 0) {
        fprintf(stderr, "selftest: system source failed\n");
        failed = 1;
    }
    if (source_network(&network) != 0) {
        fprintf(stderr, "selftest: network source failed\n");
        failed = 1;
    }
    if (source_upgrades(upgrades, UPGRADES_MAX) < 0) {
        fprintf(stderr, "selftest: upgrades source failed\n");
        failed = 1;
    }
    return failed;
}

static int selftest(void)
{
    static uint8_t buf[THEME_WIDTH * SELFTEST_LINES * 2];
    lv_display_t *disp = lv_display_create(THEME_WIDTH, THEME_HEIGHT);
    lv_display_set_buffers(disp, buf, NULL, sizeof buf, LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(disp, selftest_flush);

    theme_init();
    shell_create(lv_screen_active());
    for (size_t i = 0; i < pages_count; i++) {
        shell_show(i);
        lv_refr_now(disp);
        for (size_t d = 0; d < pages[i]->details_count; d++) {
            pages[i]->details[d].open();
            lv_refr_now(disp);
            modal_close();
        }
    }
    int failed = selftest_sources();
    printf("almanac %s selftest %s\n", ALMANAC_VERSION, failed ? "failed" : "ok");
    return failed;
}

int main(int argc, char **argv)
{
    if (argc == 2 && strcmp(argv[1], "--version") == 0) {
        printf("almanac %s\n", ALMANAC_VERSION);
        return 0;
    }
    options_t opt;
    touch_options_t touch_opt;
    if (parse_args(argc, argv, &opt) != 0 || touch_options_parse(opt.touch_spec, &touch_opt) != 0) {
        return usage();
    }

    struct sigaction sa = {.sa_handler = on_signal};
    sigaction(SIGTERM, &sa, NULL);
    sigaction(SIGINT, &sa, NULL);

    lv_init();
    lv_tick_set_cb(tick_ms);
    if (opt.selftest) {
        return selftest();
    }

    lv_display_t *disp = lv_linux_fbdev_create();
    if (disp == NULL || lv_linux_fbdev_set_file(disp, opt.fb) != LV_RESULT_OK) {
        fprintf(stderr, "almanac: cannot open framebuffer %s\n", opt.fb);
        return 1;
    }
    lv_display_set_rotation(disp, opt.rotation);

    if (touch_create(opt.touch, &touch_opt) == NULL) {
        fprintf(stderr, "almanac: running without touch\n");
    }

    theme_init();
    shell_create(lv_screen_active());

    while (!stopping) {
        uint32_t idle = lv_timer_handler();
        usleep((idle > IDLE_MAX_MS ? IDLE_MAX_MS : idle) * 1000u);
    }

    lv_deinit();
    return 0;
}
