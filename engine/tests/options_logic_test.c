#include <assert.h>
#include "../src/options_logic.h"
int main(void)
{
    int w = 640, h = 480;
    assert(options_next_volume(0) == 32);
    assert(options_next_volume(127) == 128);
    assert(options_next_volume(128) == 0);
    assert(options_next_volume(-1) == 0);
    options_next_resolution(&w, &h);
    assert(w == 800 && h == 600);
    w = 1920; h = 1080; options_next_resolution(&w, &h);
    assert(w == 640 && h == 480);
    w = 777; h = 555; options_next_resolution(&w, &h);
    assert(w == 640 && h == 480);
    return 0;
}
