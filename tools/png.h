#ifndef ALMANAC_PNG_H
#define ALMANAC_PNG_H

#include <stdint.h>

int png_write_rgb(const char *path, const uint8_t *rgb, uint32_t width, uint32_t height);

#endif
