#ifndef TUXRACER_MENU_BACKGROUND_LOGIC_H
#define TUXRACER_MENU_BACKGROUND_LOGIC_H
#include <math.h>
#define MENU_VIEW_SECONDS 20.0
#define MENU_FADE_SECONDS 1.5
#define MENU_VIEW_COUNT 5

typedef struct { double x, z, target_x, target_z; } menu_camera_path_t;
static menu_camera_path_t menu_camera_path(double width, double length, double elapsed)
{
    menu_camera_path_t p;
    double phase = elapsed / MENU_VIEW_SECONDS;
    if (phase < 0) phase = 0;
    if (phase > 1) phase = 1;
    p.x = width * (0.5 + 0.10 * sin(phase * 3.141592653589793));
    p.z = -length * (0.12 + 0.18 * phase);
    p.target_x = width * (0.5 + 0.06 * sin(phase * 3.141592653589793 + 0.5));
    p.target_z = -length * (0.22 + 0.18 * phase);
    return p;
}
static double menu_background_fade(double elapsed)
{
    double begin = elapsed / MENU_FADE_SECONDS;
    double end = (MENU_VIEW_SECONDS - elapsed) / MENU_FADE_SECONDS;
    double visibility = begin < end ? begin : end;
    if (visibility < 0) visibility = 0;
    if (visibility > 1) visibility = 1;
    return 1.0 - visibility;
}
#endif
