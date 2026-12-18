#include <assert.h>
#include "../src/options_logic.h"
int main(void)
{
    int w = 640, h = 480;
    {
        int i, volume = 0;
        for (i = 0; i <= 10; ++i) {
            assert(options_volume_percent(volume) == i * 10);
            volume = options_next_volume(volume);
        }
        assert(volume == 0);
        assert(options_next_volume(1) == 13);
        assert(options_next_volume(14) == 26);
        assert(options_next_volume(64) == 77);
        assert(options_next_volume(127) == 128);
        assert(options_next_volume(128) == 0);
        assert(options_next_volume(-1) == 0);
        assert(options_volume_percent(-1) == 0);
        assert(options_volume_percent(129) == 100);
    }
    options_next_resolution(&w, &h);
    assert(w == 800 && h == 600);
    w = 1920; h = 1080; options_next_resolution(&w, &h);
    assert(w == 640 && h == 480);
    w = 777; h = 555; options_next_resolution(&w, &h);
    assert(w == 640 && h == 480);
    return 0;
}
