#include <assert.h>
#include <math.h>
#include "stages/target_queries.h"

float vector_dot(Vec3 *a, Vec3 *b)
{
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

float vector_distance(Vec3 *a, Vec3 *b)
{
    Vec3 d = {a->x - b->x, a->y - b->y, a->z - b->z};
    return sqrtf(vector_dot(&d, &d));
}

#ifdef NONMATCHING
static void check_full_queues(void)
{
    TargetVolume volume = {0};
    TargetState target = {0}, extra = {0};
    TargetState *last = 0, *dropped = &extra;
    int hit = 0, missed = 1, first = 2, second = 2;
    Vec3 point = {0}, contact = {3, 0, 0};
    unsigned i;

    target.volumes = &volume;
    target.volume_count = 1;
    reset_target_queries();
    for (i = 1; i < TARGET_LIMIT; ++i) {
        update_target_instance(&target, 0);
    }
    update_target_instance(&target, &hit);
    update_target_instance(&extra, &missed);

    for (i = 1; i < QUERY_LIMIT; ++i) {
        query_target(&point, 0);
    }
    query_target(&point, &last);
    query_incomplete_target(&point, &dropped);

    for (i = 1; i < CONTACT_LIMIT; ++i) {
        add_target_contact(&contact);
    }
    contact.x = 1;
    add_target_contact(&contact);
    add_target_contact(&point);
    query_target_volume(0, &target, &first);
    assert(first == -1);
    query_target_volume(&point, &target, &first);
    query_target_volume(&point, &extra, &second);
    check_target_queries();

    assert(hit && !missed);
    assert(last == &target && !dropped);
    assert(first == 0 && second == -1 && volume.contact.x == 1);

    reset_target_queries();
    update_target_instance(&extra, &missed);
    query_incomplete_target(&point, &dropped);
    check_target_queries();
    assert(missed && dropped == &extra);
}
#endif

int main(void)
{
    TargetState target = {0};
    TargetState *first = &target, *second = &target;
    Vec3 outside = {2, 0, 0}, inside = {0, 0, 0};
    int hit = 1;

    /* face 0 is the plane x = 1, facing +x. the other faces have zero normals
     * and pass every point */
    target.bounds.faces[0].x = 1;
    target.bounds.faces[6].x = 1;
    reset_target_queries();
    update_target_instance(&target, &hit);
    query_target(&outside, &first);
    query_target(&inside, &second);
    assert(!first && !second && !hit);

    /* query_target copied the point. moving it now leaves the query inside */
    inside.x = 2;
    check_target_queries();
    assert(!first && second == &target && hit);

    reset_target_queries();
    target.completed = 1;
    inside.x = 0;
    update_target_instance(&target, &hit);
    query_target(&inside, &first);
    query_incomplete_target(&inside, &second);
    check_target_queries();
    assert(first == &target && !second && hit);
#ifdef NONMATCHING
    check_full_queues();
#endif
    return 0;
}
