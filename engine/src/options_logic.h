#ifndef TUXRACER_OPTIONS_LOGIC_H
#define TUXRACER_OPTIONS_LOGIC_H

/* The mixer accepts values from 0 to 128. Cycle safely even for a user-edited
 * config with an out-of-range or non-preset value. */
static int options_next_volume(int value)
{
    if (value < 0 || value >= 128) return 0;
    return ((value / 32) + 1) * 32;
}

static void options_next_resolution(int *width, int *height)
{
    static const int sizes[][2] = {
        {640, 480}, {800, 600}, {1024, 768}, {1280, 720}, {1920, 1080}
    };
    unsigned int i;
    for (i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++) {
        if (*width == sizes[i][0] && *height == sizes[i][1]) {
            i = (i + 1) % (sizeof(sizes) / sizeof(sizes[0]));
            *width = sizes[i][0]; *height = sizes[i][1];
            return;
        }
    }
    *width = sizes[0][0]; *height = sizes[0][1];
}
#endif
