#include <assert.h>
#include "../src/menu_background_logic.h"
int main(void)
{
    int i;
    assert(race_preview_fade_step(0, 0.15, 1) > 0.49 && race_preview_fade_step(0, 0.15, 1) < 0.51);
    assert(race_preview_fade_step(1, 0.125, 0) == 0.5);
    assert(race_preview_fade_step(0, 1, 0) == 0);
    assert(race_preview_fade_step(1, 1, 1) == 1);
    assert(race_preview_fade_step(0.5, -1, 0) == 0.5);
    assert(menu_background_fade(0) == 1.0);
    assert(menu_background_fade(MENU_VIEW_SECONDS) == 1.0);
    assert(menu_background_fade(MENU_VIEW_SECONDS/2) == 0.0);
    assert(menu_background_fade(-1) == 1.0);
    assert(menu_background_fade(MENU_VIEW_SECONDS + 1) == 1.0);
    for (i = 0; i <= 200; ++i) {
        menu_camera_path_t p = menu_camera_path(50, 130, MENU_VIEW_SECONDS * i / 200.0);
        assert(p.x > 0 && p.x < 50 && p.target_x > 0 && p.target_x < 50);
        assert(p.z < 0 && p.z > -130 && p.target_z < p.z && p.target_z > -130);
        assert(menu_background_fade(MENU_VIEW_SECONDS * i / 200.0) >= 0);
        assert(menu_background_fade(MENU_VIEW_SECONDS * i / 200.0) <= 1);
    }
    return 0;
}
