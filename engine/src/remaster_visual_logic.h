#ifndef TUXRACER_REMASTER_VISUAL_LOGIC_H
#define TUXRACER_REMASTER_VISUAL_LOGIC_H
#include <math.h>
/* Stateless visual-only values. Never consume the gameplay random stream. */
static inline int remaster_spray_count(double speed, int grounded, double snow, double ice)
{
    double strength = snow + ice;
    if (!grounded || speed < 3.0 || strength < 0.25) return 0;
    if (speed > 35.0) speed = 35.0;
    return 8 + (int)((speed - 3.0) * 1.5);
}
static inline double remaster_shadow_opacity(double height)
{
    if (height < 0) height = 0;
    if (height >= 4) return 0;
    return 0.12 * (1.0 - height / 4.0);
}
static inline double remaster_lightning(double time)
{
    double phase;
    if (time < 0) return 0;
    phase = fmod(time, 19.0);
    if (phase >= 13.0 && phase < 13.12) return .10 * (1.0 - (phase - 13.0) / .12);
    if (phase >= 13.30 && phase < 13.38) return .06 * (1.0 - (phase - 13.30) / .08);
    return 0;
}
#endif
