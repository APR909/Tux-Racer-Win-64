#ifndef TUXRACER_SPHERE_PRELOAD_H
#define TUXRACER_SPHERE_PRELOAD_H

/* Walk exactly the same child/sibling structure as the renderer, without
 * applying transforms, drawing pixels, or touching game state. */
static void preload_scene_spheres(const scene_node_t *node, void (*prepare)(int))
{
    const scene_node_t *child;
    if (!node) return;
    if (node->geom == Sphere) prepare(node->param.sphere.divisions);
    for (child = node->child; child != NULL; child = child->next)
        preload_scene_spheres(child, prepare);
}
#endif
