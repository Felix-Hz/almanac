#include "icon.h"

const icon_t ICON_TODAY = ICON({2, 2, 12, 2}, {2, 4, 2, 10}, {12, 4, 2, 10}, {4, 12, 8, 2},
                               {7, 5, 2, 4}, {9, 8, 2, 1});
const icon_t ICON_SYSTEM = ICON({4, 4, 8, 2}, {4, 10, 8, 2}, {4, 6, 2, 4}, {10, 6, 2, 4},
                                {5, 1, 1, 3}, {10, 1, 1, 3}, {5, 12, 1, 3}, {10, 12, 1, 3},
                                {1, 5, 3, 1}, {1, 10, 3, 1}, {12, 5, 3, 1}, {12, 10, 3, 1});
const icon_t ICON_NETWORK = ICON({2, 11, 2, 3}, {6, 8, 2, 6}, {10, 5, 2, 9}, {14, 2, 1, 12});
const icon_t ICON_POWER = ICON({7, 1, 2, 7}, {4, 3, 2, 2}, {10, 3, 2, 2}, {2, 5, 2, 6},
                               {12, 5, 2, 6}, {4, 11, 2, 2}, {10, 11, 2, 2}, {6, 13, 4, 2});

const icon_t ICON_ALL = ICON({2, 2, 5, 5}, {9, 2, 5, 5}, {2, 9, 5, 5}, {9, 9, 5, 5});
const icon_t ICON_SETTINGS = ICON({1, 3, 14, 1}, {1, 8, 14, 1}, {1, 13, 14, 1}, {9, 1, 3, 5},
                                  {3, 6, 3, 5}, {8, 11, 3, 5});

#define CLOUD_TOP {5, 1, 5, 2}, {3, 3, 9, 2}, {1, 5, 14, 4}
const icon_t ICON_WX_CLEAR = ICON({5, 5, 6, 6}, {7, 0, 2, 3}, {7, 13, 2, 3}, {0, 7, 3, 2},
                                  {13, 7, 3, 2}, {2, 2, 2, 2}, {12, 2, 2, 2}, {2, 12, 2, 2},
                                  {12, 12, 2, 2});
const icon_t ICON_WX_PARTLY = ICON({2, 2, 5, 5}, {4, 0, 1, 1}, {0, 4, 1, 1}, {8, 4, 1, 1},
                                   {4, 8, 1, 1}, {8, 6, 5, 2}, {6, 8, 9, 2}, {5, 10, 11, 3});
const icon_t ICON_WX_CLOUD = ICON({5, 3, 5, 2}, {3, 5, 9, 2}, {1, 7, 14, 4}, {2, 11, 12, 1});
const icon_t ICON_WX_FOG = ICON({2, 3, 12, 2}, {0, 7, 14, 2}, {3, 11, 12, 2});
const icon_t ICON_WX_RAIN = ICON(CLOUD_TOP, {3, 11, 1, 2}, {7, 11, 1, 2}, {11, 11, 1, 2},
                                 {5, 14, 1, 2}, {9, 14, 1, 2});
const icon_t ICON_WX_SNOW = ICON(CLOUD_TOP, {3, 12, 2, 2}, {7, 13, 2, 2}, {11, 12, 2, 2});
const icon_t ICON_WX_STORM = ICON(CLOUD_TOP, {8, 10, 3, 1}, {7, 11, 3, 1}, {6, 12, 4, 1},
                                  {8, 13, 2, 1}, {7, 14, 2, 1}, {6, 15, 2, 1});

static void icon_draw(lv_event_t *e)
{
    lv_obj_t *obj = lv_event_get_current_target_obj(e);
    const icon_t *icon = lv_event_get_user_data(e);
    lv_area_t box;
    lv_obj_get_coords(obj, &box);
    int32_t k = lv_area_get_width(&box) / ICON_SIZE;
    k = k < 1 ? 1 : k;

    lv_draw_rect_dsc_t dsc;
    lv_draw_rect_dsc_init(&dsc);
    dsc.bg_color = lv_obj_get_style_text_color(obj, LV_PART_MAIN);
    dsc.bg_opa = LV_OPA_COVER;

    lv_layer_t *layer = lv_event_get_layer(e);
    for (uint8_t i = 0; i < icon->count; i++) {
        const icon_rect_t *r = &icon->rects[i];
        lv_area_t a = {
            .x1 = box.x1 + r->x * k,
            .y1 = box.y1 + r->y * k,
            .x2 = box.x1 + (r->x + r->w) * k - 1,
            .y2 = box.y1 + (r->y + r->h) * k - 1,
        };
        lv_draw_rect(layer, &dsc, &a);
    }
}

lv_obj_t *icon_create(lv_obj_t *parent, const icon_t *icon)
{
    return icon_create_scaled(parent, icon, 1);
}

lv_obj_t *icon_create_scaled(lv_obj_t *parent, const icon_t *icon, int32_t scale)
{
    lv_obj_t *obj = lv_obj_create(parent);
    lv_obj_set_size(obj, ICON_SIZE * scale, ICON_SIZE * scale);
    lv_obj_set_clickable(obj, false);
    lv_obj_set_scrollable(obj, false);
    lv_obj_add_event_cb(obj, icon_draw, LV_EVENT_DRAW_MAIN, (void *)icon);
    return obj;
}
