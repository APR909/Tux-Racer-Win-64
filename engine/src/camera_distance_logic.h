#ifndef TUXRACER_CAMERA_DISTANCE_LOGIC_H
#define TUXRACER_CAMERA_DISTANCE_LOGIC_H
/* This is the target distance: terrain clearance may move the camera. */
static double camera_target_distance(int playing)
{
    return playing ? 4.0 * 1.30 : 4.0;
}
#endif
