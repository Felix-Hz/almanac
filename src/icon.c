#include "icon.h"

const icon_t ICON_TODAY = ICON({2, 2, 12, 2}, {2, 4, 2, 10}, {12, 4, 2, 10}, {4, 12, 8, 2},
                               {7, 5, 2, 4}, {9, 8, 2, 1});
const icon_t ICON_SYSTEM = ICON({4, 4, 8, 2}, {4, 10, 8, 2}, {4, 6, 2, 4}, {10, 6, 2, 4},
                                {5, 1, 1, 3}, {10, 1, 1, 3}, {5, 12, 1, 3}, {10, 12, 1, 3},
                                {1, 5, 3, 1}, {1, 10, 3, 1}, {12, 5, 3, 1}, {12, 10, 3, 1});
const icon_t ICON_NETWORK = ICON({2, 11, 2, 3}, {6, 8, 2, 6}, {10, 5, 2, 9}, {14, 2, 1, 12});
const icon_t ICON_POWER = ICON({7, 1, 2, 7}, {4, 3, 2, 2}, {10, 3, 2, 2}, {2, 5, 2, 6},
                               {12, 5, 2, 6}, {4, 11, 2, 2}, {10, 11, 2, 2}, {6, 13, 4, 2});

static void icon_draw(lv_event_t *e)
{
    lv_obj_t *obj = lv_event_get_current_target_obj(e);
    const icon_t *icon = lv_event_get_user_data(e);
    lv_area_t box;
    lv_obj_get_coords(obj, &box);

    lv_draw_rect_dsc_t dsc;
    lv_draw_rect_dsc_init(&dsc);
    dsc.bg_color = lv_obj_get_style_text_color(obj, LV_PART_MAIN);
    dsc.bg_opa = LV_OPA_COVER;

    lv_layer_t *layer = lv_event_get_layer(e);
    for (uint8_t i = 0; i < icon->count; i++) {
        const icon_rect_t *r = &icon->rects[i];
        lv_area_t a = {
            .x1 = box.x1 + r->x,
            .y1 = box.y1 + r->y,
            .x2 = box.x1 + r->x + r->w - 1,
            .y2 = box.y1 + r->y + r->h - 1,
        };
        lv_draw_rect(layer, &dsc, &a);
    }
}

lv_obj_t *icon_create(lv_obj_t *parent, const icon_t *icon)
{
    lv_obj_t *obj = lv_obj_create(parent);
    lv_obj_set_size(obj, ICON_SIZE, ICON_SIZE);
    lv_obj_set_clickable(obj, false);
    lv_obj_set_scrollable(obj, false);
    lv_obj_add_event_cb(obj, icon_draw, LV_EVENT_DRAW_MAIN, (void *)icon);
    return obj;
}
