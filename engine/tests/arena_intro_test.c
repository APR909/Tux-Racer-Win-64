#include <assert.h>
#include "../src/arena_intro_logic.h"
int main(void)
{
    assert(arena_intro_active(0));
    assert(!arena_intro_active(ARENA_INTRO_DURATION));
    assert(!arena_intro_active(ARENA_INTRO_DURATION + 1));
    assert(arena_intro_opacity(-1)==0);
    assert(arena_intro_opacity(0)==0);
    assert(arena_intro_opacity(.4) > .49 && arena_intro_opacity(.4) < .51);
    assert(arena_intro_opacity(1.0)==1);
    assert(arena_intro_opacity(2.0)==1);
    assert(arena_intro_opacity(3.2) > .49 && arena_intro_opacity(3.2) < .51);
    assert(arena_intro_opacity(3.6)==0);
    assert(arena_intro_opacity(10)==0);
    return 0;
}
