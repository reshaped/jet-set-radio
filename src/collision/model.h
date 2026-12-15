#ifndef JGR_COLLISION_MODEL_H
#define JGR_COLLISION_MODEL_H

#include "draw/matrix.h"
#include "collision/query.h"
#include "motion/motion.h"

/* a point that moves with its node. position is in the node's space, and
 * transform_attachments writes the point to attachment_positions[index] */
typedef struct {
    Vec3 position;
    unsigned index;
} Attachment;

typedef struct {
    Attachment *points;
    unsigned count;
} Attachments;

/* a group's node types. a COLLISION_MESH node's shape is a Geometry, and a
 * COLLISION_TRANSFORM node has no geometry */
enum { COLLISION_TRANSFORM = 0, COLLISION_MESH = 6 };

/* a node of a body's or a group's model. position, rotation and scale are its
 * bind pose in its parent's space, which a motion's channels replace. center,
 * in the node's space, is where a body part's position lies. child is the
 * node's first child, and sibling the next child of its parent */
typedef struct CollisionModel CollisionModel;
struct CollisionModel {
    unsigned short type, mask;
    void *shape;
    Attachments *attachments;
    Vec3 position;
    Angles rotation;
    Vec3 scale;
    Vec3 center;
    CollisionModel *child, *sibling;
};

/* transform_attachments writes each attachment of list, under the current
 * matrix, to attachment_positions at the attachment's index. it writes
 * nothing for a null list or a null attachment_positions. the registrations
 * set attachment_positions from their points */
extern Vec3 *attachment_positions;
void transform_attachments(Attachments *list);
/* these walk the tree from node in preorder, siblings included.
 * count_collision_parts adds 1 to *count for each node. size_collision_parts
 * adds to *size the bytes of each mesh's MovingGeometry, vertex buffers and
 * faces. init_collision_parts takes one part for each node. it takes each
 * mesh's storage from *data, and moves *data past it. for a tree it can't
 * size, the port's size_collision_parts sets *size to 0 */
void count_collision_parts(CollisionModel *node, unsigned *count);
void size_collision_parts(CollisionModel *node, unsigned *size);
void init_collision_parts(CollisionModel *node, CollisionPart **part,
                          char **data);
/* set each face's bounds to the box around its strip's vertices in the
 * current buffer. box grows to enclose those boxes */
void bound_moving_geometry(Bounds *box, MovingGeometry *geometry);
/* these pose each mesh in its node's bind pose under the current matrix,
 * and move each node's attachments. each node takes one part, in preorder. a
 * pose goes into the vertex buffer that isn't current, which then becomes
 * current. box grows to enclose the faces, and transform_collision_model
 * starts it at the current matrix's origin */
void transform_collision_parts(CollisionModel *node, CollisionPart **part,
                               Bounds *box);
void transform_collision_model(CollisionModel *node, CollisionPart *parts,
                               Bounds *box);
/* pose group at frame of motion, as transform_collision_model poses it in
 * the bind pose, and return 1. group->bounds starts at the first posed
 * node's origin. motion must not be null, and motion_formats must map its index
 * to a format. frame must lie in [0, motion->frames). the port also holds a
 * negative frame at 0, and wraps one at motion->frames or past. it returns 0
 * for a motion it can't sample, and leaves the group as it was */
int transform_collision_motion(CollisionGroup *group, Motion *motion,
                               float frame);
/* the same for a sparse track, whose channels must be below
 * KEY_CHANNEL_COUNT. the port's 0 leaves the group as it was */
int transform_collision_track(CollisionGroup *group, KeyMotion *track,
                              float frame);

/* allocate a group for model in one block, which free_collision_group frees.
 * the block holds the group, its parts and a MovingGeometry for each mesh.
 * each geometry has two vertex buffers and a copy of its mesh's faces. both
 * buffers start in the bind pose under the current matrix. model must outlive
 * the group, which reads its meshes at each pose and shares their index
 * arrays. every node's type must be a COLLISION_ value. the port returns null
 * for a null model or mesh, for another type, or when memory runs out. it
 * does the same for a mesh missing its vertices, faces or a face's indices,
 * or with an index past its vertices */
CollisionGroup *create_collision_group(CollisionModel *model);
/* pose group at frame of motion, or in its bind pose for a null motion. it
 * then queues the group as a target for the next check_collisions. that check
 * lists the group's hits in *hits, which this clears, and hits may be null.
 * id is the group's task ID. a non-null points gets each attachment's position
 * at the attachment's index. the port queues nothing for a null group or a
 * motion it can't sample. it queues nothing either for an id at TASK_COUNT
 * or past */
void register_collision_motion(CollisionGroup *group, Motion *motion,
                               float frame, Hit **hits, int id, Vec3 *points);
/* pose group as register_collision_motion does, and queue nothing */
void update_collision_motion(CollisionGroup *group, Motion *motion, float frame,
                             Vec3 *points);
/* the same as register_collision_motion, from a sparse track */
void register_collision_track(CollisionGroup *group, KeyMotion *track,
                              float frame, Hit **hits, int id, Vec3 *points);
/* queue group as register_collision_motion does, in the pose the last
 * transform left */
void register_group(CollisionGroup *group, Hit **hits, int id);
void expand_bounds(Vec3 *point, Bounds *bounds);
void free_collision_group(CollisionGroup *group);

#endif
