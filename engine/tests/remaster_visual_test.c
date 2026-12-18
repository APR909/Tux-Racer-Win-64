#include <assert.h>
#include <stdlib.h>
#include "../src/remaster_visual_logic.h"
#include "../src/course_background_logic.h"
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
    {
        const char *courses[] = {"bunny_hill", "twisty_slope", "frozen_river", "contrib/ice_canyon"};
        unsigned int i;
        assert(background_forest(courses[0]) && background_forest(courses[1]));
        assert(!background_forest(courses[2]) && !background_forest(courses[3]));
        assert(background_seed(courses[0]) != background_seed(courses[1]));
        for (i = 0; i < sizeof(courses) / sizeof(courses[0]); ++i) {
            int layer, point;
            unsigned seed = background_seed(courses[i]);
            for (layer = 0; layer < 2; ++layer) {
                double a = background_ridge_height(seed, background_forest(courses[i]), layer, 0);
                double b = background_ridge_height(seed, background_forest(courses[i]), layer, 6.28318530717958647692);
                assert(fabs(a - b) < 1e-12);
                for (point = 0; point < 96; ++point) {
                    double y = background_ridge_height(seed, background_forest(courses[i]), layer,
                                                       6.28318530717958647692 * point / 96);
                    assert(y > 0 && y < .5);
                }
            }
        }
        assert(background_cloud_offset(0, 0) == 0);
        assert(background_cloud_offset(10, 0) != background_cloud_offset(10, 1));
        assert(fabs(background_cloud_offset(10000, 1)) <= .12);
    }
    srand(42); expected = rand(); srand(42);
    (void)remaster_spray_count(15, 1, .5, .5); (void)remaster_lightning(13.01);
    (void)background_ridge_height(background_seed("bunny_hill"), 1, 0, 1);
    assert(rand() == expected);
    return 0;
}
