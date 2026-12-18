#include <assert.h>
#include <stdlib.h>
#include "../src/snowfall_logic.h"
#include "../src/bunny_visual_detail.h"

int main(void)
{
    unsigned int i;
    int expected;
    snowfall_point p, next;
    assert(bunny_visual_detail(75.0f, 1) == 112.5f);
    assert(bunny_visual_detail(75.0f, 0) == 75.0f);
    assert(bunny_visual_detail(0.0f, 1) == 0.0f);
    for (i = 0; i < 10000; ++i) {
        p = snowfall_position(i, 123.4, -500.0, 3.0, -1200.0);
        assert(p.x >= -516.0 && p.x < -484.0);
        assert(p.y >= -5.0 && p.y < 11.0);
        assert(p.z >= -1216.0 && p.z < -1184.0);
    }
    p = snowfall_position(4, 0, 0, 0, 0);
    next = snowfall_position(4, 0.1, 0, 0, 0);
    assert(p.x != next.x && p.y != next.y && p.z != next.z);
    srand(123); expected = rand();
    srand(123); (void)snowfall_position(4, 100, 1, 2, 3);
    assert(rand() == expected);
    return 0;
}
