#ifndef TUXRACER_OPTIONS_LOGIC_H
#define TUXRACER_OPTIONS_LOGIC_H

/* SDL_mixer uses integer levels 0..128. Round each 10% preset to the
 * nearest level, and advance arbitrary existing values to the next preset. */
static int options_next_volume(int value)
{
    int step;
    if (value < 0 || value >= 128) return 0;
    for (step = 1; step <= 10; ++step) {
        int preset = (step * 128 + 5) / 10;
        if (value < preset) return preset;
    }
    return 0;
}

static int options_volume_percent(int value)
{
    if (value <= 0) return 0;
    if (value >= 128) return 100;
    return (value * 100 + 64) / 128;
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
