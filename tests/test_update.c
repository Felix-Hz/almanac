#include "check.h"
#include "data/update.h"

#include <stdlib.h>

int main(void)
{
    setenv("TZ", "Pacific/Auckland", 1);
    tzset();
    // 2026-12-23 11:20 NZDT
    const time_t now = 1797978000;
    update_status_t s;
    char text[UPDATE_TEXT_MAX];

    CHECK(update_status_parse(NULL, &s) != 0 && s.state == UPDATE_NONE);
    update_status_format(&s, now, text, sizeof text);
    CHECK_STR(text, "Not checked yet");

    // What update.sh writes, one line per run.
    CHECK(update_status_parse("current 1797977400 v0.2.0\n", &s) == 0);
    CHECK(s.state == UPDATE_CURRENT && s.at == 1797977400);
    CHECK_STR(s.tag, "v0.2.0");
    update_status_format(&s, now, text, sizeof text);
    CHECK_STR(text, "Up to date \xc2\xb7 11:10");

    CHECK(update_status_parse("installed 1797977400 v0.3.0\n", &s) == 0);
    update_status_format(&s, now, text, sizeof text);
    CHECK_STR(text, "Installed v0.3.0 \xc2\xb7 11:10");

    CHECK(update_status_parse("rejected 1797977400 v0.3.0\n", &s) == 0);
    update_status_format(&s, now, text, sizeof text);
    CHECK_STR(text, "Refused v0.3.0 \xc2\xb7 11:10");

    // A result from an earlier day shows the date instead of the time.
    CHECK(update_status_parse("offline 1797807600\n", &s) == 0);
    CHECK(s.state == UPDATE_OFFLINE && s.tag[0] == '\0');
    update_status_format(&s, now, text, sizeof text);
    CHECK_STR(text, "Offline \xc2\xb7 21 Dec");

    CHECK(update_status_parse("failed 1797977400\n", &s) == 0);
    update_status_format(&s, now, text, sizeof text);
    CHECK_STR(text, "Failed \xc2\xb7 11:10");

    // A check in progress is busy, unless it has been stuck long enough to give up on.
    CHECK(update_status_parse("checking 1797977990\n", &s) == 0);
    CHECK(update_status_busy(&s, now));
    update_status_format(&s, now, text, sizeof text);
    CHECK_STR(text, "Checking...");
    CHECK(!update_status_busy(&s, now + UPDATE_STUCK_S));
    update_status_format(&s, now + UPDATE_STUCK_S, text, sizeof text);
    CHECK_STR(text, "Failed \xc2\xb7 11:19");

    // Anything unexpected reads as no result, and an odd tag is not shown.
    CHECK(update_status_parse("exploded 1797977400\n", &s) != 0 && s.state == UPDATE_NONE);
    CHECK(update_status_parse("current\n", &s) != 0);
    CHECK(update_status_parse("current -5\n", &s) != 0);
    CHECK(update_status_parse("", &s) != 0);
    CHECK(update_status_parse("rejected 1797977400 v1;rm\n", &s) == 0 && s.tag[0] == '\0');
    update_status_format(&s, now, text, sizeof text);
    CHECK_STR(text, "Refused release \xc2\xb7 11:10");
    CHECK(update_status_parse("current 1797977400 v0.2.0-extra-long-tag-text\n", &s) == 0);
    CHECK(s.tag[0] == '\0');

    // Formatting never overflows a short buffer.
    char tiny[8];
    update_status_parse("installed 1797977400 v10.20.30\n", &s);
    update_status_format(&s, now, tiny, sizeof tiny);
    CHECK(strlen(tiny) == sizeof tiny - 1);
    return CHECK_DONE();
}
