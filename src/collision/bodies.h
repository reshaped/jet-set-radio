#ifndef JGR_COLLISION_BODIES_H
#define JGR_COLLISION_BODIES_H

#include "collision/query.h"

/* a body's model node and its part share one of these types. the type says
 * what each one's shape points to: a BoundingSphere, a CapsuleBounds or a
 * BodyBox. a SHAPE_NONE node has no shape */
enum { SHAPE_NONE = 0, SHAPE_SPHERE = 2, SHAPE_CAPSULE, SHAPE_BOX };

/* one part of a body: its model node as the last transform placed it.
 * position is the node's center there, and previous the position before.
 * bounds encloses the shape, and part is the node's mask */
typedef struct {
    unsigned short type, part;
    void *shape;
    Vec3 position, previous;
    BoundingSphere bounds;
} BodyPart;

/* two bodies are tested when the accepts field of either shares a bit with
 * the other's mask. a hit this body adds to the other's list carries tag. parts
 * holds a part for each model node, in preorder, and bounds encloses them */
typedef struct {
    unsigned short mask, accepts, tag, reserved;
    struct CollisionModel *model;
    BodyPart *parts;
    unsigned count;
    BoundingSphere bounds;
} CollisionBody;

/* a contact between two parts, as one body's HIT_PAIR hit holds it. the
 * plain fields are its own part's, and the other_ fields the other body's.
 * direction is the part's move from previous to position as a unit vector, or
 * zero. speed is that move's length, and part the BodyPart's part. the hit's
 * distance is between the two positions */
struct PairHit {
    Vec3 direction, other_direction;
    float speed, other_speed;
    Vec3 position, other_position;
    Vec3 previous, other_previous;
    int part, other_part;
};

/* Ninja's overlap tests, declared with the game's shapes. S, C and B name
 * the arguments in order: a BoundingSphere, a CapsuleBounds or a BodyBox. each
 * returns 1 where the two overlap, else 0 */
int njCollisionCheckSS(BoundingSphere *a, BoundingSphere *b);
int njCollisionCheckSC(BoundingSphere *sphere, CapsuleBounds *capsule);
int njCollisionCheckBS(void *box, BoundingSphere *sphere);
int njCollisionCheckCC(CapsuleBounds *a, CapsuleBounds *b);
int njCollisionCheckBC(void *box, CapsuleBounds *capsule);
int njCollisionCheckBB(void *a, void *b);

/* test target with query unless task_used marks query's task. the caller
 * sets collision_id and collision_hits for target, and query_id and
 * query_hits for query. each pair of parts whose shapes overlap adds a
 * HIT_PAIR hit to each body's list. each hit's PairHit is from its own body's
 * side */
void test_pair(CollisionBody *target, CollisionBody *query);
void record_pair_hit(BodyPart *a, BodyPart *b);

#endif
