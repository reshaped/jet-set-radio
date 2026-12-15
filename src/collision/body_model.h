#ifndef JGR_COLLISION_BODY_MODEL_H
#define JGR_COLLISION_BODY_MODEL_H

#include "collision/bodies.h"
#include "collision/model.h"

enum { BOX_CORNERS = 8 };

/* a box's corners, laid out as NJS_BOX lays them out. corners 0 and 6 are
 * opposite */
typedef struct {
    Vec3 corners[BOX_CORNERS];
} BodyBox;

/* 1 when point lies in box or on a face of it, else 0 */
/* @bug the original never tests the face through corners 2, 5 and 6. it
 * counts a point beyond that face alone as in */
int point_in_body_box(BodyBox *box, Vec3 *point);
/* 1 when point lies inside sphere, else 0. a point on the surface is out */
int point_in_body_sphere(BoundingSphere *sphere, Vec3 *point);
/* sphere's center is the mean of the BOX_CORNERS corners. its radius is the
 * distance to the farthest */
void bound_corners(Vec3 *corners, BoundingSphere *sphere);
/* grow a into the smallest sphere that encloses a and b */
/* @bug for two spheres with one center and one radius, the original divides 0
 * by 0 */
void merge_spheres(BoundingSphere *a, BoundingSphere *b);
/* these walk the tree from node in preorder, siblings included.
 * init_body_parts takes one part for each node, a SHAPE_NONE node too. it
 * points each part's shape at *data and moves *data past it. size_body_parts
 * adds those shapes' bytes to *size. for a tree it can't size, the port's
 * size_body_parts sets *size to 0 */
void init_body_parts(CollisionModel *node, BodyPart **part, char **data);
void size_body_parts(CollisionModel *node, unsigned *size);
/* these place each part in its node's bind pose under the current matrix.
 * bounds grows to enclose them. radii keep the model's values. bounds
 * starts as a point at the current matrix's origin in transform_body */
void transform_body_parts(CollisionModel *node, BodyPart **part,
                          BoundingSphere *bounds);
void transform_body(CollisionModel *node, BodyPart *parts,
                    BoundingSphere *bounds);
/* pose each part at frame under the current matrix, and the body's sphere
 * around them, and return 1. motion must not be null, and its index must
 * map to a format. frame must lie in [0, motion->frames). the port also holds a
 * negative frame at 0 and wraps one at motion->frames or past. it returns 0
 * for a motion it can't sample, with the sphere's radius -1 */
int transform_body_motion(CollisionBody *body, Motion *motion, float frame);
/* the same for a sparse track, whose channels must be below
 * KEY_CHANNEL_COUNT. the port's 0 leaves the body as it was */
int transform_body_track(CollisionBody *body, KeyMotion *track, float frame);

/* allocate a body for model in one block. its parts start in the bind pose
 * under the current matrix, with previous equal to position. every node's type
 * must be a SHAPE_ value. the port returns null for one that isn't, or when
 * memory runs out */
CollisionBody *create_body(int mask, int accepts, int tag,
                           CollisionModel *model);
/* pose body at frame of motion, or in its bind pose for a null motion. it
 * then queues the body for the next check_collisions. that check lists the
 * body's hits in *hits, which this clears, and id is the body's task ID. a
 * non-null points gets each attachment's position at the attachment's index.
 * the port queues nothing for a null body or a motion it can't sample. it
 * queues nothing either for an id at TASK_COUNT or past */
void register_body_motion(CollisionBody *body, Motion *motion, float frame,
                          Hit **hits, int id, Vec3 *points);
/* the same as register_body_motion, from a sparse track */
void register_body_track(CollisionBody *body, KeyMotion *track, float frame,
                         Hit **hits, int id, Vec3 *points);
/* queue body as register_body_motion does, in the pose the last transform
 * left */
void register_body(CollisionBody *body, Hit **hits, int id);
void free_body(CollisionBody *body);

/* put the first part's position at its node's center under the current
 * matrix. the old position goes to previous. the other parts, the shapes and
 * the spheres stay */
void refresh_body_position(CollisionBody *body);

#endif
