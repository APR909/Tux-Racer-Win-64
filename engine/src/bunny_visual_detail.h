#ifndef TUXRACER_BUNNY_VISUAL_DETAIL_H
#define TUXRACER_BUNNY_VISUAL_DETAIL_H

/* More of the existing heightmap is retained and rendered; no new terrain
 * vertices are invented and the physics heightmap is not changed. */
static float bunny_visual_detail(float configured, int enabled)
{
    return enabled && configured > 0.0f ? configured * 1.5f : configured;
}
#endif
