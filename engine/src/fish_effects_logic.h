#ifndef TUXRACER_FISH_EFFECTS_LOGIC_H
#define TUXRACER_FISH_EFFECTS_LOGIC_H
#include <math.h>
#define REMASTER_SNOWFLAKE_COUNT 650
static inline double fish_spin_angle(double elapsed, unsigned index)
{
    return fmod(elapsed * 95.0 + (index % 11U) * 31.0, 360.0);
}
static inline int fish_mouth_open(double elapsed, unsigned index)
{
    return sin(elapsed * 4.0 + (index % 17U) * 1.7) > 0.15;
}
static inline int fish_goal_crossed(int practicing, int required, int before, int after)
{
    return !practicing && required > 0 && before < required && after >= required;
}
#endif
