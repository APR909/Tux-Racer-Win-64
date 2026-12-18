#include <assert.h>
#include <math.h>
#include "../src/camera_distance_logic.h"
int main(void)
{
    assert(fabs(camera_target_distance(0) - 4.0) < 1e-9);
    assert(fabs(camera_target_distance(1) - 5.2) < 1e-9);
    assert(fabs(camera_target_distance(1) / camera_target_distance(0) - 1.3) < 1e-9);
    return 0;
}
