/* Exercise the real SGI decoder without GL or Tcl, including corrupt inputs. */
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <time.h>

static int outstanding;
static unsigned long allocation_calls;

static void *counted_malloc(size_t size)
{
    void *ptr = malloc(size);
    if (ptr) {
        ++outstanding;
        ++allocation_calls;
    }
    return ptr;
}

static void counted_free(void *ptr)
{
    if (ptr) --outstanding;
    free(ptr);
}

static void winsys_exit(int code) { exit(code); }
#define _TUXRACER_H_
#define malloc counted_malloc
#define free counted_free
#include "../src/image.c"
#undef malloc
#undef free

static void put_u16(unsigned char *dst, unsigned int value)
{
    dst[0] = (unsigned char)(value >> 8);
    dst[1] = (unsigned char)value;
}

static int write_u32(FILE *file, unsigned int value)
{
    unsigned char bytes[4];
    bytes[0] = (unsigned char)(value >> 24);
    bytes[1] = (unsigned char)(value >> 16);
    bytes[2] = (unsigned char)(value >> 8);
    bytes[3] = (unsigned char)value;
    return fwrite(bytes, 1, sizeof(bytes), file) == sizeof(bytes);
}

static int write_header(FILE *file, unsigned int magic, unsigned int storage,
                        unsigned int bpc, unsigned int dim, unsigned int width,
                        unsigned int height, unsigned int channels,
                        unsigned int color_map)
{
    unsigned char header[512] = {0};
    put_u16(header, magic);
    header[2] = (unsigned char)storage;
    header[3] = (unsigned char)bpc;
    put_u16(header + 4, dim);
    put_u16(header + 6, width);
    put_u16(header + 8, height);
    put_u16(header + 10, channels);
    header[104] = (unsigned char)(color_map >> 24);
    header[105] = (unsigned char)(color_map >> 16);
    header[106] = (unsigned char)(color_map >> 8);
    header[107] = (unsigned char)color_map;
    return fwrite(header, 1, sizeof(header), file) == sizeof(header);
}

static unsigned char fixture_pixel(int channel, int y, int x)
{
    /* Exercise the SGI repeated-value packet alongside literal packets. */
    if (channel == 0 && y == 0) return 77;
    return (unsigned char)(20 + channel * 50 + y * 10 + x);
}

static int make_fixture_path(char *path, size_t capacity, int sequence)
{
    unsigned long token = (unsigned long)time(NULL) ^ (unsigned long)clock();
    int attempt;
    for (attempt = 0; attempt < 100; ++attempt) {
        FILE *existing;
        int written = snprintf(path, capacity,
                               "image-memory-regression-%08lx-%d-%d.rgb",
                               token, sequence, attempt);
        if (written < 0 || (size_t)written >= capacity) return 0;
        existing = fopen(path, "rb");
        if (!existing) return 1;
        fclose(existing);
    }
    return 0;
}

static int write_valid_fixture(const char *path, int storage, int channels)
{
    FILE *file = fopen(path, "wb");
    unsigned int offsets[8], sizes[8];
    unsigned int row_count = (unsigned int)(2 * channels);
    unsigned int table_end = 512u + 2u * row_count * 4u;
    unsigned int row, offset;
    int y, x, z;
    int ok = 0;

    if (!file) return 0;
    if (!write_header(file, 474, (unsigned int)storage, 1, 3, 3, 2,
                      (unsigned int)channels, 0)) goto done;
    if (!storage) {
        for (z = 0; z < channels; ++z)
            for (y = 0; y < 2; ++y)
                for (x = 0; x < 3; ++x) {
                    unsigned char pixel = fixture_pixel(z, y, x);
                    if (fwrite(&pixel, 1, 1, file) != 1) goto done;
                }
    } else {
        offset = table_end;
        for (z = 0; z < channels; ++z) {
            for (y = 0; y < 2; ++y) {
                row = (unsigned int)(y + z * 2);
                offsets[row] = offset;
                sizes[row] = (fixture_pixel(z, y, 0) == fixture_pixel(z, y, 1) &&
                              fixture_pixel(z, y, 1) == fixture_pixel(z, y, 2)) ? 3u : 5u;
                offset += sizes[row];
            }
        }
        for (row = 0; row < row_count; ++row)
            if (!write_u32(file, offsets[row])) goto done;
        for (row = 0; row < row_count; ++row)
            if (!write_u32(file, sizes[row])) goto done;
        for (z = 0; z < channels; ++z) {
            for (y = 0; y < 2; ++y) {
                unsigned char end_of_line = 0;
                unsigned char first = fixture_pixel(z, y, 0);
                unsigned char second = fixture_pixel(z, y, 1);
                unsigned char third = fixture_pixel(z, y, 2);
                if (first == second && second == third) {
                    unsigned char run = 3;
                    if (fwrite(&run, 1, 1, file) != 1 ||
                        fwrite(&first, 1, 1, file) != 1) goto done;
                } else {
                    unsigned char literal = 0x83;
                    if (fwrite(&literal, 1, 1, file) != 1 ||
                        fwrite(&first, 1, 1, file) != 1 ||
                        fwrite(&second, 1, 1, file) != 1 ||
                        fwrite(&third, 1, 1, file) != 1) goto done;
                }
                if (fwrite(&end_of_line, 1, 1, file) != 1) goto done;
            }
        }
    }
    ok = 1;
done:
    if (fclose(file) != 0) ok = 0;
    return ok;
}

static int check_valid_fixture(const char *path, int channels)
{
    IMAGE *image = ImageLoad((char *)path);
    size_t stride = ((size_t)3 * (size_t)channels + 3u) & ~(size_t)3u;
    int y, x, z, ok = 1;
    if (!image) {
        fprintf(stderr, "Could not decode generated SGI fixture %s\n", path);
        return 0;
    }
    if (image->sizeX != 3 || image->sizeY != 2 || image->sizeZ != channels) ok = 0;
    for (y = 0; ok && y < 2; ++y)
        for (x = 0; ok && x < 3; ++x)
            for (z = 0; z < channels; ++z) {
                size_t at = (size_t)y * stride + (size_t)x * (size_t)channels + (size_t)z;
                if (image->data[at] != fixture_pixel(z, y, x)) {
                    fprintf(stderr, "Decoded pixel mismatch in %s at (%d,%d,%d)\n",
                            path, x, y, z);
                    ok = 0;
                    break;
                }
            }
    counted_free(image->data);
    counted_free(image);
    if (outstanding != 0) {
        fprintf(stderr, "Generated SGI fixture left %d allocations\n", outstanding);
        ok = 0;
    }
    return ok;
}

enum invalid_fixture {
    INVALID_SHORT_HEADER,
    INVALID_MAGIC,
    INVALID_COLOR_MAP,
    INVALID_CHANNEL_COUNT,
    INVALID_BPC,
    INVALID_ZERO_DIMENSION,
    INVALID_RAW_TRUNCATED,
    INVALID_RLE_TABLE_TRUNCATED,
    INVALID_RLE_OFFSET,
    INVALID_RLE_OVERLAP,
    INVALID_RLE_ZERO_SIZE,
    INVALID_RLE_OVERSIZED_ROW,
    INVALID_RLE_TRUNCATED_LITERAL,
    INVALID_RLE_MISSING_TERMINATOR,
    INVALID_RLE_OUTPUT_OVERFLOW,
    INVALID_RLE_HUGE_TRUNCATED_TABLE,
    INVALID_RAW_HUGE_TRUNCATED,
    INVALID_COUNT
};

static int write_invalid_fixture(const char *path, enum invalid_fixture which)
{
    FILE *file = fopen(path, "wb");
    int ok = 0;
    unsigned int x0, x1, s0, s1;
    unsigned char bytes[8] = {0};
    if (!file) return 0;
    if (which == INVALID_SHORT_HEADER) {
        bytes[0] = 1; bytes[1] = 0xda;
        ok = fwrite(bytes, 1, 3, file) == 3;
        goto done;
    }
    if (which == INVALID_MAGIC) {
        ok = write_header(file, 123, 0, 1, 3, 2, 2, 1, 0);
        goto done;
    }
    if (which == INVALID_COLOR_MAP) {
        ok = write_header(file, 474, 0, 1, 3, 2, 2, 1, 1);
        goto done;
    }
    if (which == INVALID_CHANNEL_COUNT) {
        ok = write_header(file, 474, 0, 1, 3, 2, 2, 5, 0);
        goto done;
    }
    if (which == INVALID_BPC) {
        ok = write_header(file, 474, 0, 2, 3, 2, 2, 1, 0);
        goto done;
    }
    if (which == INVALID_ZERO_DIMENSION) {
        ok = write_header(file, 474, 0, 1, 3, 0, 2, 1, 0);
        goto done;
    }
    if (which == INVALID_RAW_TRUNCATED) {
        ok = write_header(file, 474, 0, 1, 3, 2, 2, 1, 0) &&
             fwrite(bytes, 1, 3, file) == 3;
        goto done;
    }
    if (which == INVALID_RLE_HUGE_TRUNCATED_TABLE) {
        ok = write_header(file, 474, 1, 1, 3, 65535, 65535, 4, 0);
        goto done;
    }
    if (which == INVALID_RAW_HUGE_TRUNCATED) {
        ok = write_header(file, 474, 0, 1, 3, 65535, 65535, 4, 0);
        goto done;
    }

    switch (which) {
    case INVALID_RLE_TABLE_TRUNCATED:
        ok = write_header(file, 474, 1, 1, 3, 2, 2, 1, 0) &&
             fwrite(bytes, 1, 4, file) == 4;
        break;
    case INVALID_RLE_OFFSET:
        ok = write_header(file, 474, 1, 1, 3, 2, 2, 1, 0) &&
             write_u32(file, 9999) && write_u32(file, 9999) &&
             write_u32(file, 1) && write_u32(file, 1);
        break;
    case INVALID_RLE_OVERLAP:
        ok = write_header(file, 474, 1, 1, 3, 2, 1, 1, 0) &&
             write_u32(file, 519) && write_u32(file, 1) &&
             fwrite(bytes, 1, 1, file) == 1;
        break;
    case INVALID_RLE_ZERO_SIZE:
        ok = write_header(file, 474, 1, 1, 3, 2, 1, 1, 0) &&
             write_u32(file, 520) && write_u32(file, 0);
        break;
    case INVALID_RLE_OVERSIZED_ROW:
        ok = write_header(file, 474, 1, 1, 3, 2, 1, 1, 0) &&
             write_u32(file, 520) && write_u32(file, 7) &&
             fwrite(bytes, 1, 7, file) == 7;
        break;
    case INVALID_RLE_TRUNCATED_LITERAL:
        x0 = 528; x1 = 530; s0 = 2; s1 = 2;
        bytes[0] = 0x82; bytes[1] = 0x01;
        ok = write_header(file, 474, 1, 1, 3, 2, 2, 1, 0) &&
             write_u32(file, x0) && write_u32(file, x1) &&
             write_u32(file, s0) && write_u32(file, s1) &&
             fwrite(bytes, 1, 2, file) == 2 && fwrite(bytes, 1, 2, file) == 2;
        break;
    case INVALID_RLE_MISSING_TERMINATOR:
        bytes[0] = 0x82; bytes[1] = 0x10; bytes[2] = 0x20;
        ok = write_header(file, 474, 1, 1, 3, 2, 1, 1, 0) &&
             write_u32(file, 520) && write_u32(file, 3) &&
             fwrite(bytes, 1, 3, file) == 3;
        break;
    case INVALID_RLE_OUTPUT_OVERFLOW:
        bytes[0] = 0x03; bytes[1] = 0x7f; bytes[2] = 0;
        ok = write_header(file, 474, 1, 1, 3, 2, 1, 1, 0) &&
             write_u32(file, 520) && write_u32(file, 3) &&
             fwrite(bytes, 1, 3, file) == 3;
        break;
    default:
        ok = 0;
        break;
    }
done:
    if (fclose(file) != 0) ok = 0;
    return ok;
}

static int run_selftests(void)
{
    char path[160];
    int channels, storage;
    enum invalid_fixture which;
    unsigned long calls_before;

    for (storage = 0; storage <= 1; ++storage) {
        for (channels = 1; channels <= 4; ++channels) {
            if (!make_fixture_path(path, sizeof(path), storage * 10 + channels)) {
                fprintf(stderr, "Could not reserve an SGI test path\n");
                return 1;
            }
            if (!write_valid_fixture(path, storage, channels) ||
                !check_valid_fixture(path, channels)) {
                remove(path);
                return 1;
            }
            if (remove(path) != 0) {
                fprintf(stderr, "Could not remove generated SGI fixture %s\n", path);
                return 1;
            }
        }
    }

    for (which = 0; which < INVALID_COUNT; ++which) {
        IMAGE *image;
        if (!make_fixture_path(path, sizeof(path), 100 + (int)which) ||
            !write_invalid_fixture(path, which)) {
            fprintf(stderr, "Could not generate malformed SGI fixture %d\n", which);
            remove(path);
            return 1;
        }
        calls_before = allocation_calls;
        image = ImageLoad(path);
        if (image) {
            counted_free(image->data);
            counted_free(image);
            fprintf(stderr, "Decoder accepted malformed SGI fixture %d\n", which);
            remove(path);
            return 1;
        }
        if (outstanding != 0) {
            fprintf(stderr, "Malformed SGI fixture %d leaked %d allocations\n",
                    which, outstanding);
            remove(path);
            return 1;
        }
        if ((which == INVALID_RLE_HUGE_TRUNCATED_TABLE ||
             which == INVALID_RAW_HUGE_TRUNCATED) &&
            allocation_calls - calls_before != 1) {
            fprintf(stderr, "Malformed SGI fixture %d allocated scanline buffers before rejection\n",
                    which);
            remove(path);
            return 1;
        }
        if (remove(path) != 0) {
            fprintf(stderr, "Could not remove generated SGI fixture %s\n", path);
            return 1;
        }
    }
    puts("SGI decoder valid-channel, malformed-input and allocation tests passed");
    return 0;
}

int main(int argc, char **argv)
{
    int i, repeat;
    if (argc == 2 && strcmp(argv[1], "--selftest") == 0)
        return run_selftests();
    if (argc < 2) return 2;
    for (i = 1; i < argc; ++i) {
        for (repeat = 0; repeat < 5; ++repeat) {
            IMAGE *image = ImageLoad(argv[i]);
            if (!image) { fprintf(stderr, "Could not decode %s\n", argv[i]); return 1; }
            counted_free(image->data);
            counted_free(image);
            if (outstanding != 0) {
                fprintf(stderr, "%s leaves %d decoder allocations after load %d\n", argv[i], outstanding, repeat + 1);
                return 1;
            }
        }
    }
    puts("Repeated SGI image loads release decoder allocations");
    return 0;
}
