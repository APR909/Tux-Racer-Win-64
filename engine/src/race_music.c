/* Select one race track per attempt, independently of the game RNG. */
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
    selected_track = race_music_next(&music_rng, getparam_new_race_music() ? RACE_MUSIC_TRACK_COUNT : 2);
    print_debug(DEBUG_SOUND, "Selected race music %u", selected_track + 1);
}

static int try_play_context(const char *context)
{
    return play_music((char*)context);
}

void play_race_music(race_music_stage_t stage)
{
    race_music_try_stage(&selected_track, stage,
                         getparam_new_race_music() ? RACE_MUSIC_TRACK_COUNT : 2,
                         try_play_context);
}
