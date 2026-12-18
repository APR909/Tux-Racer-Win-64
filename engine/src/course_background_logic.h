#ifndef TUXRACER_COURSE_BACKGROUND_LOGIC_H
#define TUXRACER_COURSE_BACKGROUND_LOGIC_H
#include <math.h>
#include <string.h>

/* Pure, deterministic visual choices. Course geometry and game RNG are untouched. */
static unsigned int background_seed(const char *course)
{
    unsigned int h = 2166136261u;
    if (!course) return h;
    while (*course) { h ^= (unsigned char)*course++; h *= 16777619u; }
    return h;
}
static int background_forest(const char *course)
{
    return course && (!strcmp(course, "bunny_hill") || !strcmp(course, "twisty_slope") ||
        !strcmp(course, "bumpy_ride") || !strcmp(course, "contrib/ingos_speedway") ||
        !strcmp(course, "contrib/jools_big_mountain") || !strcmp(course, "contrib/twin_paths"));
}
/* Periodic heights join seamlessly at angle zero. */
static double background_ridge_height(unsigned int seed, int forest, int layer, double angle)
{
    double phase = (seed % 997u) * .0063023;
    double wave = .5 + .5 * sin(3 * angle + phase);
    double detail = .5 + .5 * sin(7 * angle - phase * 1.7);
    if (forest)
        return (layer ? .045 : .16) + (layer ? .07 : .12) * wave + .025 * detail;
    return (layer ? .08 : .20) + (layer ? .12 : .20) * wave + .045 * detail;
}
static double background_cloud_offset(double time, int weather)
{
    double speed = weather == 0 ? .018 : .032;
    if (time < 0) time = 0;
    return .12 * sin(time * speed);
}
#endif
