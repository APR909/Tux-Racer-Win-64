#ifndef TUXRACER_SNOWFALL_LOGIC_H
#define TUXRACER_SNOWFALL_LOGIC_H
#include <math.h>

typedef struct { double x, y, z; } snowfall_point;

static double snowfall_wrap(double value, double span)
{
    double result = fmod(value, span);
    return result < 0.0 ? result + span : result;
}

/* Deterministic per-flake hashes do not consume the game's physics RNG. */
static double snowfall_fraction(unsigned int seed)
{
    seed = (seed ^ (seed >> 16)) * 0x7feb352dU;
    seed = (seed ^ (seed >> 15)) * 0x846ca68bU;
    seed ^= seed >> 16;
    return (double)(seed & 0xffffU) / 65536.0;
}

static snowfall_point snowfall_position(unsigned int index, double time,
                                         double cx, double cy, double cz)
{
    double x = snowfall_fraction(index * 3U + 1U) * 32.0 + time * 0.16;
    double y = snowfall_fraction(index * 3U + 2U) * 16.0 -
               time * (0.7 + snowfall_fraction(index + 500U) * 0.5);
    double z = snowfall_fraction(index * 3U + 3U) * 32.0 + time * 0.06;
    snowfall_point p;
    p.x = cx + snowfall_wrap(x - cx + 16.0, 32.0) - 16.0;
    p.y = cy + snowfall_wrap(y - cy + 8.0, 16.0) - 8.0;
    p.z = cz + snowfall_wrap(z - cz + 16.0, 32.0) - 16.0;
    return p;
}
#endif
