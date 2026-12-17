/* Small, bounded ambient adjustment; original course light data stays intact. */
#ifndef TUXRACER_VISUAL_TUNING_H
#define TUXRACER_VISUAL_TUNING_H

static float visual_tuned_ambient(float value)
{
    float tuned = value * 1.04f;
    return tuned > 1.0f ? 1.0f : tuned;
}

#endif
