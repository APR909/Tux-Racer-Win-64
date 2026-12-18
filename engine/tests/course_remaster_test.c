#include <assert.h>
#include "../src/course_remaster.h"
int main(void)
{
    const char *names[] = {"bumpy_ride", "frozen_river", "path_of_daggers", "twisty_slope",
        "contrib/downhill_fear", "contrib/ice_canyon", "contrib/ingos_speedway",
        "contrib/jools_big_mountain", "contrib/nebula", "contrib/penguins_cant_fly",
        "contrib/sentinel_towers", "contrib/twin_paths"};
    unsigned int i;
    for (i = 0; i < sizeof(names)/sizeof(names[0]); ++i) {
        assert(remaster_other_course(names[i]));
        assert(remaster_course_enabled(names[i], 0, 1));
        assert(!remaster_course_enabled(names[i], 1, 0));
    }
    assert(remaster_course_enabled("bunny_hill", 1, 0));
    assert(!remaster_course_enabled("bunny_hill", 0, 1));
    assert(!remaster_course_enabled(NULL, 1, 1));
    assert(!remaster_course_enabled("contrib/custom", 1, 1));
    assert(!remaster_course_enabled("../bunny_hill", 1, 1));
    return 0;
}
