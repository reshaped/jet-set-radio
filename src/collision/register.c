#include "collision/registration.h"
#include "motion/vector.h"

Segment *create_segment(int tag)
{
#if defined(DREAMCAST) && defined(NONMATCHING)
    Segment *segment =
        allocate_collision_bytes(sizeof(Segment), COLLISION_KIND_query);
#else
    Segment *segment = syMalloc(sizeof(Segment));
#ifdef NONMATCHING
    if (!segment) {
        return 0;
    }
#endif
#endif
    segment->tag = tag;
    return segment;
}

void register_segment(Segment *segment, Vec3 *start, Vec3 *end, Hit **hits,
                      int id, int mask)
{
    Vec3 *to, *direction;
    if (!begin_registration(segment, hits, id)) {
        return;
    }
    to = &segment->end;
    if (vector_distance(start, end) == 0) {
        return;
    }

    segment->start = *start;
    *to = *end;
    segment->mask = mask;
    segment->bounds.center.x = (to->x + segment->start.x) * 0.5F;
    segment->bounds.center.y = (to->y + segment->start.y) * 0.5F;
    segment->bounds.center.z = (to->z + segment->start.z) * 0.5F;
    segment->bounds.radius = vector_distance(&segment->start, to) * 0.5F;
    direction = &segment->direction;
    direction->x = to->x - segment->start.x;
    direction->y = to->y - segment->start.y;
    direction->z = to->z - segment->start.z;
    njUnitVector(direction);

    set_collision_entry(alloc_segment(), segment, hits, id);
}

void free_segment(Segment *segment)
{
    syFree(segment);
}

Sphere *create_sphere(int tag)
{
#if defined(DREAMCAST) && defined(NONMATCHING)
    Sphere *sphere =
        allocate_collision_bytes(sizeof(Sphere), COLLISION_KIND_query);
#else
    Sphere *sphere = syMalloc(sizeof(Sphere));
#ifdef NONMATCHING
    if (!sphere) {
        return 0;
    }
#endif
#endif
    sphere->tag = tag;
    return sphere;
}

void register_sphere(Sphere *sphere, BoundingSphere *bounds, Hit **hits, int id,
                     int mask)
{
    if (!begin_registration(sphere, hits, id)) {
        return;
    }
    sphere->bounds = *bounds;
    sphere->mask = mask;
    set_collision_entry(alloc_sphere(), sphere, hits, id);
}

void free_sphere(Sphere *sphere)
{
    syFree(sphere);
}

Capsule *create_capsule(int tag)
{
#if defined(DREAMCAST) && defined(NONMATCHING)
    Capsule *capsule =
        allocate_collision_bytes(sizeof(Capsule), COLLISION_KIND_query);
#else
    Capsule *capsule = syMalloc(sizeof(Capsule));
#ifdef NONMATCHING
    if (!capsule) {
        return 0;
    }
#endif
#endif
    capsule->tag = tag;
    return capsule;
}

void register_capsule(Capsule *capsule, Vec3 *reference_point, Vec3 *first,
                      Vec3 *second, float radius, Hit **hits, int id, int mask)
{
    if (!begin_registration(capsule, hits, id)) {
        return;
    }
    capsule->reference_point = *reference_point;
    capsule->first = *first;
    capsule->second = *second;
    capsule->radius = radius;
    capsule->mask = mask;
    capsule->bounds.center.x = (second->x + first->x) * 0.5F;
    capsule->bounds.center.y = (second->y + first->y) * 0.5F;
    capsule->bounds.center.z = (second->z + first->z) * 0.5F;
    capsule->bounds.radius = vector_distance(first, second) * 0.5F + radius;
    set_collision_entry(alloc_capsule(), capsule, hits, id);
}

void free_capsule(Capsule *capsule)
{
    syFree(capsule);
}

void register_special(void *shape, int id)
{
#ifdef NONMATCHING
    if ((unsigned)id >= TASK_COUNT) {
        shape = 0;
        id = 0;
    }
#endif
    special_target.shape = shape;
    special_target.id = id;
}
