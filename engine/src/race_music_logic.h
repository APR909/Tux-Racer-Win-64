#ifndef TUXRACER_RACE_MUSIC_LOGIC_H
#define TUXRACER_RACE_MUSIC_LOGIC_H
#include <stdint.h>
typedef enum { RACE_MUSIC_INTRO, RACE_MUSIC_RACING, RACE_MUSIC_PAUSED } race_music_stage_t;

/* Independent PRNG: never consumes rand(), which is also used by gameplay. */
static unsigned race_music_next(uint32_t *state)
{
    uint32_t x = *state;
    if (!x) x = UINT32_C(0x6d2b79f5);
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    *state = x;
    return (unsigned)(x >> 31);
}
static const char *race_music_context(unsigned track, race_music_stage_t stage)
{
    static const char *const names[2][3] = {
        {"intro", "racing", "paused"},
        {"intro_alt", "racing_alt", "paused_alt"}
    };
    if ((unsigned)stage >= 3) return NULL;
    return names[track ? 1 : 0][stage];
}
#endif
