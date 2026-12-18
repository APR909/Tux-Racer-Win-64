#ifndef TUXRACER_RACE_MUSIC_LOGIC_H
#define TUXRACER_RACE_MUSIC_LOGIC_H
#include <stdint.h>
#define RACE_MUSIC_TRACK_COUNT 5
typedef enum { RACE_MUSIC_INTRO, RACE_MUSIC_RACING, RACE_MUSIC_PAUSED } race_music_stage_t;

/* Xorshift cycles through the 2^32-1 nonzero values; rejection sampling
 * provides an even choice among two or five tracks without gameplay rand(). */
static unsigned race_music_next(uint32_t *state, unsigned count)
{
    uint32_t x = *state, value;
    uint32_t limit;
    if (count == 0 || count > RACE_MUSIC_TRACK_COUNT) return 0;
    limit = UINT32_MAX - (UINT32_MAX % count);
    if (!x) x = UINT32_C(0x6d2b79f5);
    do {
        x ^= x << 13; x ^= x >> 17; x ^= x << 5;
        value = x - 1U;
    } while (value >= limit);
    *state = x;
    return (unsigned)(value % count);
}
static const char *race_music_context(unsigned track, race_music_stage_t stage)
{
    static const char *const names[RACE_MUSIC_TRACK_COUNT][3] = {
        {"intro", "racing", "paused"},
        {"intro_alt", "racing_alt", "paused_alt"},
        {"intro_remix1", "racing_remix1", "paused_remix1"},
        {"intro_remix2", "racing_remix2", "paused_remix2"},
        {"intro_remix3", "racing_remix3", "paused_remix3"}
    };
    if (track >= RACE_MUSIC_TRACK_COUNT || (unsigned)stage >= 3) return NULL;
    return names[track][stage];
}
/* Try each context once; keep a successful fallback for later race stages. */
static int race_music_try_stage(unsigned *selected, race_music_stage_t stage,
                                unsigned count, int (*play)(const char *))
{
    unsigned offset;
    if (!count || count > RACE_MUSIC_TRACK_COUNT || (unsigned)stage >= 3) return 0;
    if (*selected >= count) *selected = 0;
    for (offset = 0; offset < count; ++offset) {
        unsigned track = (*selected + offset) % count;
        if (play(race_music_context(track, stage))) {
            *selected = track;
            return 1;
        }
    }
    return 0;
}
#endif
