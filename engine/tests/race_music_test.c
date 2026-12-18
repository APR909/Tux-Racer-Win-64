#include <assert.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "../src/race_music_logic.h"
static int calls;
static int only_remix2(const char *context)
{
    ++calls;
    return !strcmp(context, "intro_remix2") || !strcmp(context, "paused_remix2");
}
static int none(const char *context) { (void)context; ++calls; return 0; }
int main(void)
{
    uint32_t a = 1, b = 1, zero = 0;
    unsigned seen[RACE_MUSIC_TRACK_COUNT] = {0};
    int i, expected;
    for (i = 0; i < 10000; ++i) {
        unsigned pick = race_music_next(&a, RACE_MUSIC_TRACK_COUNT);
        assert(pick == race_music_next(&b, RACE_MUSIC_TRACK_COUNT) && pick < RACE_MUSIC_TRACK_COUNT);
        ++seen[pick];
    }
    for (i=0; i<RACE_MUSIC_TRACK_COUNT; ++i) assert(seen[i] > 1700 && seen[i] < 2300);
    (void)race_music_next(&zero, RACE_MUSIC_TRACK_COUNT); assert(zero != 0);
    assert(!strcmp(race_music_context(0, RACE_MUSIC_INTRO), "intro"));
    assert(!strcmp(race_music_context(1, RACE_MUSIC_RACING), "racing_alt"));
    assert(!strcmp(race_music_context(2, RACE_MUSIC_PAUSED), "paused_remix1"));
    assert(!strcmp(race_music_context(3, RACE_MUSIC_INTRO), "intro_remix2"));
    assert(!strcmp(race_music_context(4, RACE_MUSIC_RACING), "racing_remix3"));
    assert(race_music_context(5, RACE_MUSIC_INTRO) == NULL);
    assert(race_music_context(0, (race_music_stage_t)3) == NULL);
    {
        unsigned selected = 1;
        calls = 0;
        assert(race_music_try_stage(&selected, RACE_MUSIC_INTRO, 5, only_remix2));
        assert(selected == 3 && calls == 3);
        calls = 0;
        assert(race_music_try_stage(&selected, RACE_MUSIC_PAUSED, 5, only_remix2));
        assert(selected == 3 && calls == 1);
        calls = 0;
        assert(!race_music_try_stage(&selected, RACE_MUSIC_RACING, 5, none));
        assert(calls == RACE_MUSIC_TRACK_COUNT && selected == 3);
        calls = 0;
        assert(!race_music_try_stage(&selected, (race_music_stage_t)3, 5, none) && calls == 0);
    }
    {
        unsigned selected = 0;
        unsigned counts[2] = {0, 0};
        for (i = 0; i < 10000; ++i) ++counts[race_music_next(&a, 2)];
        assert(counts[0] > 4500 && counts[1] > 4500);
        calls = 0;
        assert(!race_music_try_stage(&selected, RACE_MUSIC_INTRO, 2, only_remix2));
        assert(calls == 2 && selected == 0);
        selected = 4; calls = 0;
        assert(!race_music_try_stage(&selected, RACE_MUSIC_INTRO, 2, none));
        assert(selected == 0 && calls == 2);
    }
    srand(73); expected = rand(); srand(73); (void)race_music_next(&a, RACE_MUSIC_TRACK_COUNT);
    assert(rand() == expected);
    return 0;
}
