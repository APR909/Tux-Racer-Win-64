#include <assert.h>
#include <stddef.h>
/* Minimal nodes expose the same fields used by the shared traversal. */
typedef struct node {
    struct node *child, *next;
    enum { Empty, Sphere } geom;
    union { struct { int divisions; } sphere; } param;
} scene_node_t;
#include "../src/sphere_preload.h"
static int seen[20], count;
static void record(int divisions) { seen[count++] = divisions; }
int main(void)
{
    scene_node_t root = {0}, a = {0}, b = {0}, nested = {0};
    root.child = &a; a.next = &b; a.child = &nested;
    a.geom = Sphere; a.param.sphere.divisions = 6;
    nested.geom = Sphere; nested.param.sphere.divisions = 12;
    b.geom = Sphere; b.param.sphere.divisions = 6;
    preload_scene_spheres(NULL, record);
    assert(count == 0);
    preload_scene_spheres(&root, record);
    assert(count == 3 && seen[0] == 6 && seen[1] == 12 && seen[2] == 6);
    return 0;
}
