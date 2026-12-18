/* Select one original race track per attempt, independently of the game RNG. */
#include "tuxracer.h"
#include "audio.h"
#include "loop.h"
#include "race_music.h"
#include <stdint.h>
#include <time.h>

static uint32_t music_rng;
static unsigned selected_track;

void race_music_begin_attempt(void)
{
    if (!music_rng) {
        music_rng = (uint32_t)time(NULL) ^ (uint32_t)(get_clock_time() * 1000.0) ^
                    (uint32_t)(uintptr_t)&music_rng;
    }
    selected_track = race_music_next(&music_rng);
    print_debug(DEBUG_SOUND, "Selected original race music %u", selected_track + 1);
}

void play_race_music(race_music_stage_t stage)
{
    const char *preferred = race_music_context(selected_track, stage);
    const char *fallback = race_music_context(selected_track ^ 1U, stage);
    if (preferred && !play_music((char*)preferred) && fallback)
        play_music((char*)fallback);
}
