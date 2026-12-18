#ifndef TUXRACER_WEATHER_EFFECTS_LOGIC_H
#define TUXRACER_WEATHER_EFFECTS_LOGIC_H
/* Purely visual and bounded; gameplay physics and RNG are unaffected. */
static inline int weather_rain_count(int rain, int storm)
{
    return storm ? 650 : (rain ? 360 : 0);
}
static inline double weather_rain_time(double time) { return time * 7.0; }
#endif
