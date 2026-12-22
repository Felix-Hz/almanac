#include "check.h"
#include "platform/touch_map.h"

#include <errno.h>

static void report(touch_state_t *s, int x, int y, bool down)
{
    touch_state_abs_x(s, x);
    touch_state_abs_y(s, y);
    touch_state_button(s, down);
    touch_state_sync(s);
}

int main(void)
{
    touch_options_t o;
    CHECK(touch_options_parse(NULL, &o) == 0);
    CHECK(o.invert_x && !o.invert_y && !o.swap_xy && o.x_min == 220 && o.y_max == 3780);
    CHECK(touch_options_parse("invx,invy,swap,debug,cal=10:4000:20:3900", &o) == 0);
    CHECK(!o.invert_x && o.invert_y && o.swap_xy && o.debug);
    CHECK(o.x_min == 10 && o.x_max == 4000 && o.y_min == 20 && o.y_max == 3900);
    CHECK(touch_options_parse("cal=4000:10:20:3900", &o) == -EINVAL);
    CHECK(touch_options_parse("cal=1:2:3:4x", &o) == -EINVAL);
    CHECK(touch_options_parse("bogus", &o) == -EINVAL);

    touch_options_parse(NULL, &o);
    touch_point_t p = touch_map(&o, 3960, 320, 480, 320);
    CHECK(p.x == 0 && p.y == 0);
    p = touch_map(&o, 220, 3780, 480, 320);
    CHECK(p.x == 479 && p.y == 319);
    p = touch_map(&o, 0, 9999, 480, 320);
    CHECK(p.x == 479 && p.y == 319);

    // A tap on the left tab, as logged on the panel, lands on Today (x 0..91, y 272..319).
    p = touch_map(&o, 3600, 3530, 480, 320);
    CHECK(p.x >= 0 && p.x < 92 && p.y >= 272);
    // A tap on the power button lands on it (x 432..479).
    p = touch_map(&o, 400, 3530, 480, 320);
    CHECK(p.x >= 432 && p.y >= 272);

    // LVGL rotates native points by 90 degrees as x' = 479 - y, y' = x; to_native must invert that.
    for (int32_t x = 0; x < 480; x += 37) {
        for (int32_t y = 0; y < 320; y += 29) {
            touch_point_t n = touch_to_native(TOUCH_ROT_90, 480, 320, (touch_point_t){x, y});
            CHECK(n.x >= 0 && n.x < 320 && n.y >= 0 && n.y < 480);
            CHECK(479 - n.y == x && n.x == y);
            n = touch_to_native(TOUCH_ROT_270, 480, 320, (touch_point_t){x, y});
            CHECK(n.y == x && 319 - n.x == y);
        }
    }

    touch_state_t s;
    touch_state_reset(&s);
    CHECK(!touch_state_take_pressed(&s));

    // The panel sends BTN_TOUCH before the coordinates; nothing counts until SYN_REPORT.
    touch_state_button(&s, true);
    touch_state_abs_x(&s, 1000);
    CHECK(!s.down);
    touch_state_abs_y(&s, 2000);
    CHECK(touch_state_sync(&s));
    CHECK(s.raw_x == 1000 && s.raw_y == 2000);
    CHECK(touch_state_take_pressed(&s));

    // A tap that starts and ends between two polls is still reported once as pressed.
    touch_state_reset(&s);
    report(&s, 500, 600, true);
    report(&s, 500, 600, false);
    CHECK(!s.down);
    CHECK(touch_state_take_pressed(&s));
    CHECK(!touch_state_take_pressed(&s));
    CHECK(s.raw_x == 500 && s.raw_y == 600);

    // One outlier in a held press is trimmed out.
    touch_state_reset(&s);
    report(&s, 1000, 1000, true);
    report(&s, 1010, 990, true);
    report(&s, 3900, 200, true);
    report(&s, 1005, 995, true);
    CHECK(s.raw_x > 990 && s.raw_x < 1020 && s.raw_y > 980 && s.raw_y < 1010);

    // A new press does not inherit samples from the last one.
    report(&s, 0, 0, false);
    report(&s, 3000, 3000, true);
    CHECK(s.raw_x == 3000 && s.raw_y == 3000);

    return CHECK_DONE();
}
