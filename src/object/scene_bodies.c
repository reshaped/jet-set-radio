#include "collision/bodies.h"
#include "collision/model.h"

#define SCENE_SPHERE(mask, bounds)                                             \
    {SHAPE_SPHERE, mask, &(bounds), 0, {0}, {0}, {1, 1, 1}, {0}, 0, 0}

static BoundingSphere scene_sphere = {{0, 0, 0}, 5};
static CollisionModel scene_nodes[3] = {
    SCENE_SPHERE(35, scene_sphere),
    SCENE_SPHERE(36, scene_sphere),
    SCENE_SPHERE(37, scene_sphere),
};

CollisionModel *graffiti_bodies[3] = {&scene_nodes[0], &scene_nodes[1],
                                      &scene_nodes[2]};

static BoundingSphere small_health_sphere = {{0, 0, 0}, 5};
CollisionModel small_health_body = SCENE_SPHERE(33, small_health_sphere);

static BoundingSphere large_health_sphere = {{0, 0, 0}, 7.5F};
CollisionModel large_health_body = SCENE_SPHERE(34, large_health_sphere);
