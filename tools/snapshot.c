#include "modal.h"
#include "page.h"
#include "png.h"
#include "shell.h"
#include "theme.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

static uint8_t draw_buf[THEME_WIDTH * THEME_HEIGHT * 2];
static uint8_t rgb[THEME_WIDTH * THEME_HEIGHT * 3];

static uint32_t tick_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint32_t)(ts.tv_sec * 1000 + ts.tv_nsec / 1000000);
}

static void flush(lv_display_t *disp, const lv_area_t *area, uint8_t *px)
{
    const uint16_t *src = (const uint16_t *)px;
    for (int32_t y = area->y1; y <= area->y2; y++) {
        for (int32_t x = area->x1; x <= area->x2; x++) {
            uint16_t c = *src++;
            uint8_t r = (c >> 11) & 0x1f, g = (c >> 5) & 0x3f, b = c & 0x1f;
            uint8_t *o = &rgb[((size_t)y * THEME_WIDTH + (size_t)x) * 3];
            o[0] = (uint8_t)((r << 3) | (r >> 2));
            o[1] = (uint8_t)((g << 2) | (g >> 4));
            o[2] = (uint8_t)((b << 3) | (b >> 2));
        }
    }
    lv_display_flush_ready(disp);
}

static int capture(lv_display_t *disp, const char *dir, const char *page, const char *detail)
{
    lv_obj_invalidate(lv_screen_active());
    lv_obj_invalidate(lv_layer_top());
    lv_refr_now(disp);

    char name[48], path[512];
    snprintf(name, sizeof name, "%s%s%s", page, detail ? "-" : "", detail ? detail : "");
    for (char *c = name; *c; c++) {
        *c = (char)(*c >= 'A' && *c <= 'Z' ? *c + 32 : *c);
    }
    snprintf(path, sizeof path, "%s/%s.png", dir, name);
    int err = png_write_rgb(path, rgb, THEME_WIDTH, THEME_HEIGHT);
    if (err != 0) {
        fprintf(stderr, "snapshot: %s: %s\n", path, strerror(-err));
        return 1;
    }
    printf("%s\n", path);
    return 0;
}

int main(int argc, char **argv)
{
    const char *dir = argc > 1 ? argv[1] : "build/snapshots";

    lv_init();
    lv_tick_set_cb(tick_ms);
    lv_display_t *disp = lv_display_create(THEME_WIDTH, THEME_HEIGHT);
    lv_display_set_color_format(disp, LV_COLOR_FORMAT_RGB565);
    lv_display_set_buffers(disp, draw_buf, NULL, sizeof draw_buf, LV_DISPLAY_RENDER_MODE_FULL);
    lv_display_set_flush_cb(disp, flush);

    theme_init();
    shell_create(lv_screen_active());

    int failed = 0;
    for (size_t i = 0; i < pages_count; i++) {
        shell_show(i);
        failed |= capture(disp, dir, pages[i]->name, NULL);
        for (size_t d = 0; d < pages[i]->details_count; d++) {
            pages[i]->details[d].open();
            failed |= capture(disp, dir, pages[i]->name, pages[i]->details[d].name);
            modal_close();
        }
    }
    shell_show_launcher();
    failed |= capture(disp, dir, "All", NULL);
    return failed;
}
