#ifndef TUXRACER_COURSE_REMASTER_H
#define TUXRACER_COURSE_REMASTER_H
#include <string.h>

/* Restrict shared visuals to shipped courses, never arbitrary user courses. */
static int remaster_other_course(const char *course)
{
    static const char *const courses[] = {
        "bumpy_ride", "frozen_river", "path_of_daggers", "twisty_slope",
        "contrib/downhill_fear", "contrib/ice_canyon", "contrib/ingos_speedway",
        "contrib/jools_big_mountain", "contrib/nebula", "contrib/penguins_cant_fly",
        "contrib/sentinel_towers", "contrib/twin_paths"
    };
    unsigned int i;
    if (!course) return 0;
    for (i = 0; i < sizeof(courses)/sizeof(courses[0]); ++i)
        if (strcmp(course, courses[i]) == 0) return 1;
    return 0;
}
static int remaster_course_enabled(const char *course, int bunny, int others)
{
    if (!course) return 0;
    if (strcmp(course, "bunny_hill") == 0) return bunny != 0;
    return others && remaster_other_course(course);
}
#endif
