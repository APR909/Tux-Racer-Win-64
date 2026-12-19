#include <assert.h>
#include <math.h>
#include <stdio.h>
#include "../src/fish_model_logic.h"

static void check_close(double actual, double expected)
{
    assert(fabs(actual - expected) < 1e-9);
}

int main(void)
{
    const fish_model_profile_t *rings = fish_model_profile();
    int ring, side;
    for (ring = 0; ring < FISH_MODEL_RING_COUNT; ++ring) {
        assert(rings[ring].half_height > 0.0);
        assert(rings[ring].half_depth > 0.0);
        if (ring) assert(rings[ring].along > rings[ring - 1].along);
        for (side = 0; side <= FISH_MODEL_SIDE_COUNT; ++side) {
            fish_model_point_t point = fish_model_body_point(ring, side, 1.0, 1.0);
            fish_model_point_t normal = fish_model_body_normal(ring, side, 1.0, 1.0);
            double normal_length = sqrt(normal.x * normal.x + normal.y * normal.y +
                                        normal.z * normal.z);
            assert(isfinite(point.x) && isfinite(point.y) && isfinite(point.z));
            assert(isfinite(normal.x) && isfinite(normal.y) && isfinite(normal.z));
            assert(fabs(normal_length - 1.0) < 1e-9);
            assert(point.x >= -0.43 && point.x <= 0.48);
            assert(point.y >= 0.28 && point.y <= 0.76);
            assert(fabs(point.z) <= rings[ring].half_depth + 1e-9);
        }
    }

    {
        fish_model_point_t top = fish_model_surface_point(0.04, 0, 2.0, 1.0);
        fish_model_point_t bottom = fish_model_surface_point(0.04, 6, 2.0, 1.0);
        fish_model_point_t left = fish_model_surface_point(0.04, 3, 2.0, 1.0);
        fish_model_point_t right = fish_model_surface_point(0.04, 9, 2.0, 1.0);
        check_close(top.y + bottom.y, 1.04);
        check_close(top.z, 0.0);
        check_close(bottom.z, 0.0);
        check_close(left.y, right.y);
        check_close(left.z, -right.z);
    }
    assert(fabs(fish_model_profile_at(-10.0).along - rings[0].along) < 1e-9);
    assert(fabs(fish_model_profile_at(10.0).along - rings[FISH_MODEL_RING_COUNT - 1].along) < 1e-9);
    assert(fabs(fish_model_tail_wag(0.0, 1)) <= 13.0);
    assert(fabs(fish_model_bob(0.0, 1, 2.0)) <= 0.024);
    assert(fish_model_tail_wag(0.0, 1) != fish_model_tail_wag(0.5, 1));
    assert(fish_model_bob(0.0, 1, 2.0) != fish_model_bob(0.5, 1, 2.0));
    puts("3D herring mesh profile, normals and animation bounds passed");
    return 0;
}
