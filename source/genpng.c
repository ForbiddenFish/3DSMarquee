#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

static uint32_t crc32_buf(const uint8_t *data, size_t len) {
    uint32_t c = 0xffffffffu;
    for (size_t i = 0; i < len; i++) {
        c ^= data[i];
        for (int k = 0; k < 8; k++)
            c = (c & 1) ? (0xedb88320u ^ (c >> 1)) : (c >> 1);
    }
    return c ^ 0xffffffffu;
}

static uint32_t adler32_buf(const uint8_t *data, size_t len) {
    uint32_t s1 = 1, s2 = 0;
    for (size_t i = 0; i < len; i++) {
        s1 = (s1 + data[i]) % 65521u;
        s2 = (s2 + s1) % 65521u;
    }
    return (s2 << 16) | s1;
}

static void write_be32(FILE *f, uint32_t v) {
    uint8_t b[4] = {(v >> 24) & 0xff, (v >> 16) & 0xff, (v >> 8) & 0xff, v & 0xff};
    fwrite(b, 1, 4, f);
}

static void write_chunk(FILE *f, const char type[4], const uint8_t *data, uint32_t len) {
    write_be32(f, len);
    fwrite(type, 1, 4, f);
    if (len > 0) fwrite(data, 1, len, f);
    size_t buf_len = 4 + len;
    uint8_t *buf = malloc(buf_len);
    memcpy(buf, type, 4);
    if (len > 0) memcpy(buf + 4, data, len);
    write_be32(f, crc32_buf(buf, buf_len));
    free(buf);
}

int main(void) {
    const uint32_t w = 48, h = 48;
    const size_t row_bytes = 1 + w * 4;
    const size_t raw_len = row_bytes * h;
    uint8_t *raw = calloc(1, raw_len);
    for (uint32_t y = 0; y < h; y++) {
        uint8_t *row = raw + y * row_bytes;
        row[0] = 0;
        for (uint32_t x = 0; x < w; x++) {
            uint8_t *px = row + 1 + x * 4;
            px[0] = 25; px[1] = 40; px[2] = 70; px[3] = 255;
        }
    }

    size_t max_zlib = 2 + ((raw_len + 65534) / 65535) * 5 + raw_len + 4;
    uint8_t *zdata = malloc(max_zlib);
    size_t zpos = 0;
    zdata[zpos++] = 0x78;
    zdata[zpos++] = 0x01;
    size_t offset = 0;
    while (offset < raw_len) {
        size_t chunk = raw_len - offset;
        if (chunk > 65535) chunk = 65535;
        int is_last = (offset + chunk >= raw_len) ? 1 : 0;
        zdata[zpos++] = is_last ? 0x01 : 0x00;
        uint16_t len16 = (uint16_t)chunk;
        uint16_t nlen16 = (uint16_t)~len16;
        zdata[zpos++] = len16 & 0xff;
        zdata[zpos++] = (len16 >> 8) & 0xff;
        zdata[zpos++] = nlen16 & 0xff;
        zdata[zpos++] = (nlen16 >> 8) & 0xff;
        memcpy(zdata + zpos, raw + offset, chunk);
        zpos += chunk;
        offset += chunk;
    }
    uint32_t adler = adler32_buf(raw, raw_len);
    zdata[zpos++] = (adler >> 24) & 0xff;
    zdata[zpos++] = (adler >> 16) & 0xff;
    zdata[zpos++] = (adler >> 8) & 0xff;
    zdata[zpos++] = adler & 0xff;

    FILE *f = fopen("build/icon.png", "wb");
    const uint8_t sig[8] = {137, 80, 78, 71, 13, 10, 26, 10};
    fwrite(sig, 1, 8, f);

    uint8_t ihdr[13] = {
        (w >> 24) & 0xff, (w >> 16) & 0xff, (w >> 8) & 0xff, w & 0xff,
        (h >> 24) & 0xff, (h >> 16) & 0xff, (h >> 8) & 0xff, h & 0xff,
        8, 6, 0, 0, 0
    };
    write_chunk(f, "IHDR", ihdr, 13);
    write_chunk(f, "IDAT", zdata, (uint32_t)zpos);
    write_chunk(f, "IEND", NULL, 0);
    fclose(f);
    free(zdata);
    free(raw);
    return 0;
}
