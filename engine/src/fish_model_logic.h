/* Lightweight herring mesh profile and animation helpers. */
#ifndef TUXRACER_FISH_MODEL_LOGIC_H
#define TUXRACER_FISH_MODEL_LOGIC_H

#include <math.h>

#define FISH_MODEL_RING_COUNT 9
#define FISH_MODEL_SIDE_COUNT 12
#define FISH_MODEL_PI 3.14159265358979323846

typedef struct {
    double along;
    double half_height;
    double half_depth;
} fish_model_profile_t;

typedef struct {
    double x;
    double y;
    double z;
} fish_model_point_t;

static inline const fish_model_profile_t *fish_model_profile(void)
{
    static const fish_model_profile_t rings[FISH_MODEL_RING_COUNT] = {
        {-0.43, 0.010, 0.010},
        {-0.35, 0.085, 0.058},
        {-0.25, 0.165, 0.102},
        {-0.12, 0.220, 0.130},
        { 0.04, 0.240, 0.140},
        { 0.19, 0.205, 0.118},
        { 0.32, 0.135, 0.082},
        { 0.43, 0.060, 0.045},
        { 0.48, 0.009, 0.010}
    };
    return rings;
}

static inline fish_model_profile_t fish_model_profile_at(double along)
{
    const fish_model_profile_t *rings = fish_model_profile();
    fish_model_profile_t result;
    int i;
    if (along <= rings[0].along) return rings[0];
    if (along >= rings[FISH_MODEL_RING_COUNT - 1].along)
        return rings[FISH_MODEL_RING_COUNT - 1];
    for (i = 0; i < FISH_MODEL_RING_COUNT - 1; ++i) {
        if (along <= rings[i + 1].along) {
            double t = (along - rings[i].along) /
                       (rings[i + 1].along - rings[i].along);
            result.along = along;
            result.half_height = rings[i].half_height +
                t * (rings[i + 1].half_height - rings[i].half_height);
            result.half_depth = rings[i].half_depth +
                t * (rings[i + 1].half_depth - rings[i].half_depth);
            return result;
        }
    }
    return rings[FISH_MODEL_RING_COUNT - 1];
}

static inline fish_model_point_t fish_model_surface_point(
    double along, int side, double diameter, double height)
{
    const fish_model_profile_t ring = fish_model_profile_at(along);
    double theta = (double)(side % FISH_MODEL_SIDE_COUNT) *
                   (2.0 * FISH_MODEL_PI / FISH_MODEL_SIDE_COUNT);
    fish_model_point_t point;
    point.x = along * diameter;
    point.y = (0.52 + ring.half_height * cos(theta)) * height;
    point.z = ring.half_depth * sin(theta) * diameter;
    return point;
}

static inline fish_model_point_t fish_model_body_point(
    int ring_index, int side, double diameter, double height)
{
    const fish_model_profile_t ring = fish_model_profile()[ring_index];
    return fish_model_surface_point(ring.along, side, diameter, height);
}

static inline fish_model_point_t fish_model_body_normal(
    int ring_index, int side, double diameter, double height)
{
    const fish_model_profile_t *rings = fish_model_profile();
    int previous = ring_index > 0 ? ring_index - 1 : ring_index;
    int next = ring_index + 1 < FISH_MODEL_RING_COUNT ? ring_index + 1 : ring_index;
    double theta = (double)(side % FISH_MODEL_SIDE_COUNT) *
                   (2.0 * FISH_MODEL_PI / FISH_MODEL_SIDE_COUNT);
    double cosine = cos(theta), sine = sin(theta);
    double dx = rings[next].along - rings[previous].along;
    double radius_y = rings[ring_index].half_height * height;
    double radius_z = rings[ring_index].half_depth * diameter;
    double slope_y, slope_z, length;
    fish_model_point_t normal;

    if (dx <= 0.0 || radius_y <= 0.0 || radius_z <= 0.0 ||
        diameter <= 0.0 || height <= 0.0) {
        normal.x = 0.0; normal.y = cosine; normal.z = sine;
        return normal;
    }
    slope_y = height * (rings[next].half_height - rings[previous].half_height) /
              (diameter * dx);
    slope_z = (rings[next].half_depth - rings[previous].half_depth) / dx;
    normal.x = -(cosine * cosine * slope_y / radius_y +
                 sine * sine * slope_z / radius_z);
    normal.y = cosine / radius_y;
    normal.z = sine / radius_z;
    length = sqrt(normal.x * normal.x + normal.y * normal.y + normal.z * normal.z);
    if (length > 0.0) {
        normal.x /= length;
        normal.y /= length;
        normal.z /= length;
    }
    return normal;
}

static inline double fish_model_tail_wag(double elapsed, unsigned index)
{
    return sin(elapsed * 9.0 + (double)(index % 17U) * 0.83) * 13.0;
}

static inline double fish_model_bob(double elapsed, unsigned index, double height)
{
    return sin(elapsed * 2.8 + (double)(index % 13U) * 1.17) * height * 0.012;
}

#endif
