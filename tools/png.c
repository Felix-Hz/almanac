#include "png.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { STORED_BLOCK_MAX = 65535 };

static uint32_t crc32_update(uint32_t crc, const uint8_t *buf, size_t len)
{
    for (size_t i = 0; i < len; i++) {
        crc ^= buf[i];
        for (int k = 0; k < 8; k++) {
            crc = (crc & 1) ? 0xedb88320u ^ (crc >> 1) : crc >> 1;
        }
    }
    return crc;
}

static uint32_t adler32(const uint8_t *buf, size_t len)
{
    uint32_t a = 1, b = 0;
    for (size_t i = 0; i < len; i++) {
        a = (a + buf[i]) % 65521u;
        b = (b + a) % 65521u;
    }
    return (b << 16) | a;
}

static void be32(uint8_t *out, uint32_t v)
{
    out[0] = (uint8_t)(v >> 24);
    out[1] = (uint8_t)(v >> 16);
    out[2] = (uint8_t)(v >> 8);
    out[3] = (uint8_t)v;
}

static void write_chunk(FILE *f, const char *type, const uint8_t *data, uint32_t len)
{
    uint8_t head[8];
    be32(head, len);
    memcpy(head + 4, type, 4);
    fwrite(head, 1, sizeof head, f);
    fwrite(data, 1, len, f);
    uint32_t crc = crc32_update(0xffffffffu, head + 4, 4);
    crc = crc32_update(crc, data, len) ^ 0xffffffffu;
    uint8_t tail[4];
    be32(tail, crc);
    fwrite(tail, 1, sizeof tail, f);
}

int png_write_rgb(const char *path, const uint8_t *rgb, uint32_t width, uint32_t height)
{
    size_t stride = (size_t)width * 3;
    size_t raw_len = (size_t)height * (stride + 1);
    size_t blocks = (raw_len + STORED_BLOCK_MAX - 1) / STORED_BLOCK_MAX;
    size_t z_len = 2 + raw_len + blocks * 5 + 4;
    uint8_t *raw = malloc(raw_len);
    uint8_t *z = malloc(z_len);
    if (raw == NULL || z == NULL) {
        free(raw);
        free(z);
        return -ENOMEM;
    }

    for (uint32_t y = 0; y < height; y++) {
        uint8_t *row = raw + (size_t)y * (stride + 1);
        row[0] = 0;
        memcpy(row + 1, rgb + (size_t)y * stride, stride);
    }

    uint8_t *p = z;
    *p++ = 0x78;
    *p++ = 0x01;
    for (size_t off = 0; off < raw_len; off += STORED_BLOCK_MAX) {
        size_t n = raw_len - off < STORED_BLOCK_MAX ? raw_len - off : STORED_BLOCK_MAX;
        *p++ = off + n == raw_len ? 1 : 0;
        *p++ = (uint8_t)n;
        *p++ = (uint8_t)(n >> 8);
        *p++ = (uint8_t)~n;
        *p++ = (uint8_t)(~n >> 8);
        memcpy(p, raw + off, n);
        p += n;
    }
    be32(p, adler32(raw, raw_len));
    free(raw);

    uint8_t ihdr[13] = {0};
    be32(ihdr, width);
    be32(ihdr + 4, height);
    ihdr[8] = 8;
    ihdr[9] = 2;

    int err = 0;
    FILE *f = fopen(path, "wb");
    if (f == NULL) {
        err = -errno;
    } else {
        static const uint8_t sig[8] = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n'};
        fwrite(sig, 1, sizeof sig, f);
        write_chunk(f, "IHDR", ihdr, sizeof ihdr);
        write_chunk(f, "IDAT", z, (uint32_t)z_len);
        write_chunk(f, "IEND", NULL, 0);
        err = ferror(f) ? -EIO : 0;
        if (fclose(f) != 0 && err == 0) {
            err = -errno;
        }
    }
    free(z);
    return err;
}
