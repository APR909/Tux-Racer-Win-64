#include <assert.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include "../src/texture_scale_logic.h"
int main(void)
{
    int w, h;
    size_t row_bytes, total_bytes;
    assert(texture_scaled_dimensions(1024, 512, 512, &w, &h) && w == 512 && h == 256);
    assert(texture_scaled_dimensions(512, 1024, 512, &w, &h) && w == 256 && h == 512);
    assert(texture_scaled_dimensions(1024, 1024, 512, &w, &h) && w == 512 && h == 512);
    assert(texture_scaled_dimensions(100, 30, 512, &w, &h) && w == 100 && h == 30);
    assert(texture_scaled_dimensions(65535, 1, 256, &w, &h) && w == 256 && h == 1);
    assert(texture_scaled_dimensions(333, 777, 256, &w, &h) && w == 110 && h == 256);
    assert(!texture_scaled_dimensions(1, 1, 0, &w, &h));
    assert(!texture_scaled_dimensions(0, 1, 256, &w, &h));
    assert(!texture_scaled_dimensions(1, 1, 256, NULL, &h));
    assert(texture_scaled_buffer_size(3, 2, 3, &row_bytes, &total_bytes));
    assert(row_bytes == 12 && total_bytes == 24);
    assert(texture_scaled_buffer_size(3, 2, 1, &row_bytes, &total_bytes));
    assert(row_bytes == 4 && total_bytes == 8);
    assert(texture_scaled_buffer_size(3, 2, 2, &row_bytes, &total_bytes));
    assert(row_bytes == 8 && total_bytes == 16);
    assert(texture_scaled_buffer_size(3, 2, 4, &row_bytes, &total_bytes));
    assert(row_bytes == 12 && total_bytes == 24);
    assert(!texture_scaled_buffer_size(INT_MAX, 2, 0, &row_bytes, &total_bytes));
    assert(!texture_scaled_buffer_size(1, 0, 4, &row_bytes, &total_bytes));
    assert(!texture_scaled_buffer_size(1, 1, 4, NULL, &total_bytes));
    puts("Texture limit scaling preserves aspect ratio and safe row sizes");
    return 0;
}
