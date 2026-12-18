#ifndef TUXRACER_MENU_TITLE_LOGIC_H
#define TUXRACER_MENU_TITLE_LOGIC_H
#include <math.h>
typedef struct { double width, height, angle, scale, glow; } menu_title_pose_t;
static menu_title_pose_t menu_title_pose(int screen_width, int screen_height,
                                        double time, int motion)
{
    menu_title_pose_t p;
    p.width = screen_height * (256.0/480.0);
    if (p.width < 256.0) p.width = 256.0;
    if (p.width > 384.0) p.width = 384.0;
    if (p.width > screen_width - 32.0) p.width = screen_width - 32.0;
    if (p.width < 1.0) p.width = 1.0;
    p.height = p.width * 0.5;
    p.angle = motion ? 1.3 * sin(time * 0.65) : 0.0;
    p.scale = motion ? 1.0 + 0.012 * sin(time * 0.9) : 1.0;
    p.glow = motion ? 0.08 + 0.07 * (0.5 + 0.5 * sin(time * 1.15)) : 0.0;
    return p;
}
#endif
