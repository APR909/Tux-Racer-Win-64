#include <assert.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "../src/race_music_logic.h"
int main(void)
{
    uint32_t a = 1, b = 1, zero = 0;
    unsigned seen[2] = {0, 0};
    int i, expected;
    for (i = 0; i < 1000; ++i) {
        unsigned pick = race_music_next(&a);
        assert(pick == race_music_next(&b) && pick < 2);
        ++seen[pick];
    }
    assert(seen[0] > 300 && seen[1] > 300);
    (void)race_music_next(&zero); assert(zero != 0);
    assert(!strcmp(race_music_context(0, RACE_MUSIC_INTRO), "intro"));
    assert(!strcmp(race_music_context(0, RACE_MUSIC_RACING), "racing"));
    assert(!strcmp(race_music_context(0, RACE_MUSIC_PAUSED), "paused"));
    assert(!strcmp(race_music_context(1, RACE_MUSIC_INTRO), "intro_alt"));
    assert(!strcmp(race_music_context(1, RACE_MUSIC_RACING), "racing_alt"));
    assert(!strcmp(race_music_context(1, RACE_MUSIC_PAUSED), "paused_alt"));
    assert(race_music_context(0, (race_music_stage_t)3) == NULL);
    srand(73); expected = rand(); srand(73); (void)race_music_next(&a);
    assert(rand() == expected);
    return 0;
}
