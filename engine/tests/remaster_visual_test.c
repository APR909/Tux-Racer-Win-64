#include <assert.h>
#include <stdlib.h>
#include "../src/remaster_visual_logic.h"
int main(void)
{
    int expected, count;
    assert(remaster_spray_count(0, 1, 1, 0) == 0);
    assert(remaster_spray_count(20, 0, 1, 0) == 0);
    assert(remaster_spray_count(20, 1, 0, 0) == 0);
    count = remaster_spray_count(20, 1, 1, 0);
    assert(count > 8 && count < remaster_spray_count(35, 1, 0, 1));
    assert(remaster_spray_count(500, 1, 1, 0) <= 56);
    assert(remaster_shadow_opacity(-1) == remaster_shadow_opacity(0));
    assert(remaster_shadow_opacity(2) < remaster_shadow_opacity(0));
    assert(remaster_shadow_opacity(4) == 0);
    assert(remaster_lightning(-1) == 0 && remaster_lightning(0) == 0);
    assert(remaster_lightning(13) > 0 && remaster_lightning(13) <= .10);
    assert(remaster_lightning(13.2) == 0 && remaster_lightning(13.31) > 0);
    srand(42); expected = rand(); srand(42);
    (void)remaster_spray_count(15, 1, .5, .5); (void)remaster_lightning(13.01);
    assert(rand() == expected);
    return 0;
}
