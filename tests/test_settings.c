#include "check.h"
#include "data/settings.h"

static const char *const KEYS[] = {"today", "system", "network", "settings", "extra"};
enum { NKEYS = 5 };

int main(void)
{
    settings_t s;
    settings_parse(NULL, KEYS, NKEYS, &s);
    CHECK(s.rotate_s == 30 && s.off_start_min == SETTINGS_OFF && s.pinned == 0x7 && !s.flipped);

    settings_parse("rotate=15\noff=23:00-07:00\nscreen=flipped\npinned=network,settings\n", KEYS,
                   NKEYS, &s);
    CHECK(s.rotate_s == 15);
    CHECK(s.off_start_min == 23 * 60 && s.off_end_min == 7 * 60);
    CHECK(s.pinned == 0xC && s.flipped);

    // The written file reads back to the same settings.
    char buf[SETTINGS_TEXT_MAX];
    CHECK(settings_write(&s, KEYS, NKEYS, buf, sizeof buf) > 0);
    CHECK_STR(buf, "rotate=15\noff=23:00-07:00\nscreen=flipped\npinned=network,settings\n");
    settings_t back;
    settings_parse(buf, KEYS, NKEYS, &back);
    CHECK(back.rotate_s == s.rotate_s && back.off_start_min == s.off_start_min &&
          back.off_end_min == s.off_end_min && back.pinned == s.pinned &&
          back.flipped == s.flipped);
    CHECK(settings_write(&s, KEYS, NKEYS, buf, 20) < 0);

    // A bad value keeps that setting's default and leaves the rest alone.
    settings_parse("rotate=17\noff=25:00-07:00\npinned=gone\n# note\nnoise\nrotate=60\n", KEYS,
                   NKEYS, &s);
    CHECK(s.rotate_s == 60 && s.off_start_min == SETTINGS_OFF && s.pinned == 0x7);
    settings_parse("pinned=today,system,network,settings,extra\n", KEYS, NKEYS, &s);
    CHECK(s.pinned == 0x7);
    settings_parse("off=07:00-07:00\nrotate=0\n", KEYS, NKEYS, &s);
    CHECK(s.off_start_min == SETTINGS_OFF && s.rotate_s == 0);
    settings_parse("off=23:00-07:00\noff=never\n", KEYS, NKEYS, &s);
    CHECK(s.off_start_min == SETTINGS_OFF);
    settings_parse("screen=upside\n", KEYS, NKEYS, &s);
    CHECK(!s.flipped);
    settings_parse("screen=flipped\nscreen=normal\n", KEYS, NKEYS, &s);
    CHECK(!s.flipped);

    // An overnight window covers both sides of midnight; a daytime one does not wrap.
    settings_parse("off=23:00-07:00\n", KEYS, NKEYS, &s);
    CHECK(settings_off_now(&s, 23 * 60) && settings_off_now(&s, 2 * 60));
    CHECK(settings_off_now(&s, 7 * 60 - 1) && !settings_off_now(&s, 7 * 60));
    CHECK(!settings_off_now(&s, 12 * 60) && !settings_off_now(&s, 23 * 60 - 1));
    settings_parse("off=09:30-17:00\n", KEYS, NKEYS, &s);
    CHECK(settings_off_now(&s, 9 * 60 + 30) && !settings_off_now(&s, 17 * 60));
    CHECK(!settings_off_now(&s, 0));
    s = settings_defaults();
    CHECK(!settings_off_now(&s, 0));

    CHECK(settings_pin_count(0xB) == 3);
    return CHECK_DONE();
}
