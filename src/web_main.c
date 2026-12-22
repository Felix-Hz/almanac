#include "platform/touch_map.h"
#include "shell.h"
#include "theme.h"

#include <emscripten.h>

void web_init(void);
int web_frame(uint32_t ms);
uint32_t *web_pixels(void);
void web_pointer(int x, int y, int down);

static uint8_t draw_buf[THEME_WIDTH * THEME_HEIGHT * 2];
static uint32_t rgba[THEME_WIDTH * THEME_HEIGHT];
static uint32_t now_ms;
static int dirty;
static touch_state_t touch;
static const touch_options_t identity = {
    .x_min = 0, .x_max = THEME_WIDTH - 1, .y_min = 0, .y_max = THEME_HEIGHT - 1};

static uint32_t tick(void)
{
    return now_ms;
}

static void flush(lv_display_t *disp, const lv_area_t *area, uint8_t *px)
{
    bool flipped = lv_display_get_rotation(disp) == LV_DISPLAY_ROTATION_180;
    const uint16_t *src = (const uint16_t *)px;
    for (int32_t y = area->y1; y <= area->y2; y++) {
        for (int32_t x = area->x1; x <= area->x2; x++) {
            uint16_t c = *src++;
            uint32_t r = (c >> 11) & 0x1f, g = (c >> 5) & 0x3f, b = c & 0x1f;
            r = (r << 3) | (r >> 2);
            g = (g << 2) | (g >> 4);
            b = (b << 3) | (b >> 2);
            int32_t ox = flipped ? THEME_WIDTH - 1 - x : x;
            int32_t oy = flipped ? THEME_HEIGHT - 1 - y : y;
            rgba[(size_t)oy * THEME_WIDTH + (size_t)ox] = 0xff000000u | (b << 16) | (g << 8) | r;
        }
    }
    dirty = 1;
    lv_display_flush_ready(disp);
}

static void read_pointer(lv_indev_t *indev, lv_indev_data_t *data)
{
    (void)indev;
    touch_point_t p = touch_map(&identity, touch.raw_x, touch.raw_y, THEME_WIDTH, THEME_HEIGHT);
    data->point.x = p.x;
    data->point.y = p.y;
    data->state = touch_state_take_pressed(&touch) ? LV_INDEV_STATE_PRESSED
                                                   : LV_INDEV_STATE_RELEASED;
}

EMSCRIPTEN_KEEPALIVE void web_init(void)
{
    lv_init();
    lv_tick_set_cb(tick);
    lv_display_t *disp = lv_display_create(THEME_WIDTH, THEME_HEIGHT);
    lv_display_set_buffers(disp, draw_buf, NULL, sizeof draw_buf, LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(disp, flush);
    lv_indev_t *indev = lv_indev_create();
    lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(indev, read_pointer);
    touch_state_reset(&touch);
    theme_init();
    shell_create(lv_screen_active());
}

EMSCRIPTEN_KEEPALIVE int web_frame(uint32_t ms)
{
    now_ms = ms;
    lv_timer_handler();
    int was = dirty;
    dirty = 0;
    return was;
}

EMSCRIPTEN_KEEPALIVE uint32_t *web_pixels(void)
{
    return rgba;
}

EMSCRIPTEN_KEEPALIVE void web_pointer(int x, int y, int down)
{
    touch_state_abs_x(&touch, x);
    touch_state_abs_y(&touch, y);
    touch_state_button(&touch, down != 0);
    touch_state_sync(&touch);
}
