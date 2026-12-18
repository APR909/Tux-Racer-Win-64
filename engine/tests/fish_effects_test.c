#include <assert.h>
#include <stdlib.h>
#include "../src/fish_effects_logic.h"
int main(void)
{
    int i, open=0, closed=0, expected;
    assert(REMASTER_SNOWFLAKE_COUNT > 360 && REMASTER_SNOWFLAKE_COUNT <= 700);
    for (i=0; i<100; ++i) {
        double angle = fish_spin_angle(i*.1, (unsigned)i);
        assert(angle >= 0 && angle < 360);
        if (fish_mouth_open(i*.1, (unsigned)i)) ++open; else ++closed;
    }
    assert(open && closed && fish_spin_angle(0,0) != fish_spin_angle(1,0));
    assert(fish_goal_crossed(0, 3, 2, 3));
    assert(fish_goal_crossed(0, 3, 2, 4));
    assert(!fish_goal_crossed(0, 3, 3, 4));
    assert(!fish_goal_crossed(0, 3, 1, 2));
    assert(!fish_goal_crossed(1, 3, 2, 3));
    assert(!fish_goal_crossed(0, 0, 0, 1));
    srand(79); expected=rand(); srand(79);
    (void)fish_spin_angle(3,4); (void)fish_mouth_open(3,4);
    assert(rand()==expected);
    return 0;
}
