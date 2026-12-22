#include "page.h"

const page_t *const pages[] = {&page_today, &page_system, &page_network};
const size_t pages_count = sizeof pages / sizeof pages[0];
