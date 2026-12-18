#ifndef TUX_ARENA_INTRO_LOGIC_H
#define TUX_ARENA_INTRO_LOGIC_H
#define ARENA_INTRO_DURATION 3.6
static double arena_intro_opacity(double elapsed)
{
    double fade_in = elapsed / 0.8;
    double fade_out = (ARENA_INTRO_DURATION - elapsed) / 0.8;
    double value = fade_in < fade_out ? fade_in : fade_out;
    if (value < 0) return 0;
    return value > 1 ? 1 : value;
}
static int arena_intro_active(double elapsed)
{
    return elapsed < ARENA_INTRO_DURATION;
}
#endif
