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
/* Leave room for the subtitle above the main menu buttons. */
static menu_title_pose_t menu_title_main_pose(int w, int h, double time, int motion)
{
    menu_title_pose_t p = menu_title_pose(w, h, time, motion);
    p.width *= 0.92; p.height *= 0.92; p.depth *= 0.92;
    return p;
}
static double menu_title_subtitle_y(int screen_height, menu_title_pose_t pose)
{
    return screen_height - pose.height - 48.0;
}
static double splash_title_subtitle_y(int screen_height, menu_title_pose_t pose)
{
    return screen_height/2.0 + 20.0 - pose.height/2.0 - 30.0;
}
#endif
