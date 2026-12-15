#include "motion/vector.h"
#include "player/player.h"
#include "runtime.h"
#include "motion/aim.h"
#include "enemy/enemy_group.h"
#include "draw/matrix.h"
#include "stages/group.h"

typedef struct {
    float x, z;
} PathPoint;
typedef struct {
    int angle;
    float distance;
} PathCone;

/* a, b and c are the cross products of a triangle's corners in turn. each
 * corner is relative to the skater. the skater is in the triangle, or on an
 * edge, when no two y components differ in sign */
#define SAME_SIDE(a, b, c)                                                     \
    (((a).y >= 0 && (b).y >= 0 && (c).y >= 0) ||                               \
     ((a).y <= 0 && (b).y <= 0 && (c).y <= 0))

/* test_data is four corners in world x and z. the area is the triangles 0-1-2
 * and 3-1-2 */
int path_test_world_area(Task *task)
{
    EnemyTask *enemy = (EnemyTask *)task;
    PathPoint *area = enemy->test_data;
    Vec3 *p = &enemy->player->position;
    Vec3 a, b, c, ab, bc, ca;

    a.y = b.y = c.y = 0;
    a.x = area[0].x - p->x;
    a.z = area[0].z - p->z;
    b.x = area[1].x - p->x;
    b.z = area[1].z - p->z;
    c.x = area[2].x - p->x;
    c.z = area[2].z - p->z;
    vector_cross(&a, &b, &ab);
    vector_cross(&b, &c, &bc);
    vector_cross(&c, &a, &ca);
    if (SAME_SIDE(ab, bc, ca)) {
        return 1;
    }
    a.x = area[3].x - p->x;
    a.z = area[3].z - p->z;
    vector_cross(&a, &b, &ab);
    vector_cross(&c, &a, &ca);
    if (SAME_SIDE(ab, bc, ca)) {
        return 1;
    }
    return 0;
}

int path_test_facing_cone(Task *task)
{
    EnemyTask *enemy = (EnemyTask *)task;
    PathCone *cone = enemy->test_data;
    Vec3 delta, facing;

    delta.x = enemy->player->position.x - enemy->position.x;
    delta.z = enemy->player->position.z - enemy->position.z;
    delta.y = 0.0F;
    if (delta.x * delta.x + delta.z * delta.z >
        cone->distance * cone->distance) {
        return 0;
    }
    angles_to_vector(&enemy->rotation, &facing);
    return angle_between_vectors(&delta, &facing) <= cone->angle;
}

typedef struct {
    PathPoint start, end;
} PathLine;

/* write where a and b meet when each is extended past its ends, and return 1.
 * it returns zero when it finds no such point, though point->x may be written
 * by then */
int intersect_path_lines(PathPoint *point, PathLine *a, PathLine *b)
{
    float ma, mb, ax, bx, ca, cb;

    ax = a->end.x - a->start.x;
    if (ax == 0.0F) {
        point->x = a->start.x;
        ma = 0.0F;
    } else {
        ma = (a->end.z - a->start.z) / ax;
    }
    bx = b->end.x - b->start.x;
    if (bx == 0.0F) {
        point->x = b->start.x;
        mb = 0.0F;
    } else {
        mb = (b->end.z - b->start.z) / bx;
    }

    /* @bug not only parallel lines return zero here. so do lines whose
     * slopes differ only in sign, and a line of constant x, whose slope is
     * taken as zero, with one of constant z. both pairs meet */
    if (fabsf(ma) == fabsf(mb)) {
        return 0;
    }
    if (ax == 0.0F) {
        cb = b->start.z - mb * b->start.x;
        point->z = cb + mb * point->x;
    } else if (bx == 0.0F) {
        ca = a->start.z - ma * a->start.x;
        point->z = ca + ma * point->x;
    } else if (ma != 0.0F && mb != 0.0F) {
        ca = a->start.z - ma * a->start.x;
        cb = b->start.z - mb * b->start.x;
        point->x = (cb - ca) / (ma - mb);
        point->z = ma * point->x + ca;
    } else if (ma == 0.0F) {
        cb = b->start.z - mb * b->start.x;
        point->z = a->start.z;
        point->x = (point->z - cb) / mb;
    } else if (mb == 0.0F) {
        ca = a->start.z - ma * a->start.x;
        point->z = b->start.z;
        point->x = (point->z - ca) / ma;
    }
    return 1;
}

#define CHECK_INTERVAL(value, a, b)                                            \
    do {                                                                       \
        if ((a) < (b)) {                                                       \
            if ((value) < (a) || (value) > (b))                                \
                return 0;                                                      \
        } else {                                                               \
            if ((value) < (b) || (value) > (a))                                \
                return 0;                                                      \
        }                                                                      \
    } while (0)

int path_test_segment_crossing(Task *task)
{
    EnemyTask *enemy = (EnemyTask *)task;
    PathLine *line = enemy->test_data;
    PathLine motion;
    PathPoint point;

    motion.start.x = enemy->target_position.x;
    motion.start.z = enemy->target_position.z;
    motion.end.x = enemy->player->position.x;
    motion.end.z = enemy->player->position.z;
    if (!intersect_path_lines(&point, &motion, line)) {
        return 0;
    }
    CHECK_INTERVAL(point.x, line->start.x, line->end.x);
    CHECK_INTERVAL(point.z, line->start.z, line->end.z);
    CHECK_INTERVAL(point.x, motion.start.x, motion.end.x);
    CHECK_INTERVAL(point.z, motion.start.z, motion.end.z);
    return 1;
}

int path_test_directed_crossing(Task *task)
{
    EnemyTask *enemy = (EnemyTask *)task;
    PathLine *line = enemy->test_data;
    PathLine motion;
    Vec3 boundary, travel, cross;
    PathPoint point;

    motion.start.x = enemy->target_position.x;
    motion.start.z = enemy->target_position.z;
    motion.end.x = enemy->player->position.x;
    motion.end.z = enemy->player->position.z;
    if (!intersect_path_lines(&point, &motion, line)) {
        return 0;
    }
    CHECK_INTERVAL(point.x, line->start.x, line->end.x);
    CHECK_INTERVAL(point.z, line->start.z, line->end.z);
    CHECK_INTERVAL(point.x, motion.start.x, motion.end.x);
    CHECK_INTERVAL(point.z, motion.start.z, motion.end.z);

    boundary.x = line->end.x - line->start.x;
    boundary.y = 0;
    boundary.z = line->end.z - line->start.z;
    travel.x = motion.end.x - motion.start.x;
    travel.y = 0;
    travel.z = motion.end.z - motion.start.z;
    vector_cross(&boundary, &travel, &cross);
    if (cross.y >= 0.0F) {
        return 1;
    }
    return 0;
}

int path_test_radius_xz(Task *task)
{
    EnemyTask *enemy = (EnemyTask *)task;
    float *radius = enemy->test_data;
    float x = enemy->player->position.x - enemy->position.x;
    float z = enemy->player->position.z - enemy->position.z;
    return x * x + z * z <= (*radius) * (*radius);
}

/* path_test_world_area with the corners in the enemy's frame: about its
 * position, turned by its yaw */
int path_test_local_area(Task *task)
{
    PathPoint *area = ((EnemyTask *)task)->test_data;
    Vec3 *p = &((EnemyTask *)task)->player->position;
    Vec3 a, b, c, ab, bc, ca;
    Vec3 local[4], world[4];

    a.y = b.y = c.y = 0;
    local[0].x = area[0].x;
    local[0].z = area[0].z;
    local[1].x = area[1].x;
    local[1].z = area[1].z;
    local[2].x = area[2].x;
    local[2].z = area[2].z;
    local[3].x = area[3].x;
    local[3].z = area[3].z;
    local[0].y = local[1].y = local[2].y = local[3].y = 0;

    njPushMatrixEx();
    njUnitMatrix(0);
    njTranslateEx(&((EnemyTask *)task)->position);
    rotate_y(((EnemyTask *)task)->rotation.y);
    transform_points(local, world, 4);
    njPopMatrixEx();

    a.x = world[0].x - p->x;
    a.z = world[0].z - p->z;
    b.x = world[1].x - p->x;
    b.z = world[1].z - p->z;
    c.x = world[2].x - p->x;
    c.z = world[2].z - p->z;
    vector_cross(&a, &b, &ab);
    vector_cross(&b, &c, &bc);
    vector_cross(&c, &a, &ca);
    if (SAME_SIDE(ab, bc, ca)) {
        return 1;
    }
    a.x = world[3].x - p->x;
    a.z = world[3].z - p->z;
    vector_cross(&a, &b, &ab);
    vector_cross(&c, &a, &ca);
    if (SAME_SIDE(ab, bc, ca)) {
        return 1;
    }
    return 0;
}
