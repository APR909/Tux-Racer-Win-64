#ifndef TUXRACER_MENU_TITLE_LOGIC_H
#define TUXRACER_MENU_TITLE_LOGIC_H
#include <math.h>
typedef struct { double width, height, roll, yaw, pitch, depth, glow; } menu_title_pose_t;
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
    p.depth = p.width * 0.12;
    p.roll = motion ? 3.0 * sin(time * 0.8) : 0.0;
    p.yaw = motion ? 20.0 + 14.0 * sin(time * 0.7) : 20.0;
    p.pitch = motion ? 4.0 * sin(time * 0.55) : 0.0;
    p.glow = motion ? 0.14 + 0.18 * (0.5 + 0.5 * sin(time * 1.4)) : 0.0;
    return p;
}
#endif
