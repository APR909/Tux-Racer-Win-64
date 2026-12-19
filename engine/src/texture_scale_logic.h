#ifndef TUXRACER_TEXTURE_SCALE_LOGIC_H
#define TUXRACER_TEXTURE_SCALE_LOGIC_H

#include <stddef.h>

/* Preserve aspect ratio when a driver cannot hold the original image.
 * Dimensions are positive and capped; rounding never creates a zero side. */
static int texture_scaled_dimensions(int width, int height, int maximum,
                                     int *out_width, int *out_height)
{
    double scale;
    int w, h;
    if (width <= 0 || height <= 0 || maximum <= 0 || !out_width || !out_height)
        return 0;
    if (width <= maximum && height <= maximum) {
        *out_width = width;
        *out_height = height;
        return 1;
    }
    scale = (double)maximum / (width > height ? width : height);
    w = (int)(width * scale + .5);
    h = (int)(height * scale + .5);
    *out_width = w < 1 ? 1 : (w > maximum ? maximum : w);
    *out_height = h < 1 ? 1 : (h > maximum ? maximum : h);
    return 1;
}

/* Calculate the GLU destination layout without overflowing size_t. */
static int texture_scaled_buffer_size(int width, int height, int channels,
                                      size_t *out_row_bytes,
                                      size_t *out_total_bytes)
{
    size_t size_max = (size_t)-1;
    size_t row_bytes;
    if (width <= 0 || height <= 0 || channels < 1 || channels > 4 ||
        out_row_bytes == NULL || out_total_bytes == NULL ||
        (size_t)width > (size_max - 3u) / (size_t)channels)
        return 0;
    row_bytes = ((size_t)width * (size_t)channels + 3u) & ~(size_t)3u;
    if (row_bytes == 0 || (size_t)height > size_max / row_bytes)
        return 0;
    *out_row_bytes = row_bytes;
    *out_total_bytes = row_bytes * (size_t)height;
    return 1;
}
#endif
