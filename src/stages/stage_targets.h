#ifndef JGR_STAGE_TARGETS_H
#define JGR_STAGE_TARGETS_H

#include "stages/placements.h"
#include "draw/material.h"
#include "stages/stage_parents.h"
#include "stages/maps.h"
#include "motion/motion.h"
#include "textures/texture.h"

/* a target's vertex list is one Ninja vertex chunk and an end word. the
 * chunk's first word holds its type in the low bits. its second word holds
 * the vertex count in the high half. each vertex ends with its diffuse
 * color */
enum TargetVertexFormat {
    TARGET_VERTEX_TYPE_MASK = 63,
    TARGET_XYZ_COLOR = 35,
    TARGET_XYZ_NORMAL_COLOR = 42,
    TARGET_XYZ_WORDS = 4,
    TARGET_XYZ_NORMAL_WORDS = 7
};
#define TARGET_COUNT_SHIFT 16 /* down to the second word's vertex count */
#define TARGET_HEADER_WORDS 2 /* before the first vertex */
#define TARGET_LIST_EXTRA_BYTES 12 /* the header and the end word */

enum TargetProgress { TARGETS_PENDING, TARGETS_COMPLETE };
enum TargetClass { TARGET_OPTIONAL, TARGET_REQUIRED, TARGET_EXCLUDED };
enum { TARGET_AREA_COUNT = 6, TARGET_GROUP_COUNT = 3 };

typedef struct {
    Vec3 position;
    int fields[4];
    int radial_facing;
} TargetPoint;

typedef struct {
    ConvexVolume bounds;
    Vec3 position, contact;
    int camera_fov;
    float camera_duration;
} TargetVolume;

/* a tree that mirrors the target's model tree node for node. a vertex word's
 * high half is the stroke that paints the vertex. its low half is the
 * progress in that stroke where the vertex starts to fade in */
typedef struct TargetPaint TargetPaint;
struct TargetPaint {
    unsigned *vertices;
    TargetPaint *child, *sibling;
};

struct StageObject {
    /* an index into capture_slots. completing the target sets
     * target_status[group - 1] */
    int group;
    Vec3 position;
    Angles rotation;
    Vec3 model_scale;
    Vec3 center, normal;
    Vec3 marker, scale;
    ConvexVolume bounds;
    unsigned camera_mask;
    TargetPoint *points;
    unsigned point_count;
    TargetVolume *volumes;
    unsigned volume_count;
    Model *model;
    TargetPaint *paint;
};

typedef struct TargetState {
    Vec3 center, normal;
    ConvexVolume bounds;
    TargetPoint *points;
    unsigned point_count;
    TargetVolume *volumes;
    unsigned volume_count;
    StageObject *object;
    Model *model;
    float matrix[4][4], parent_matrix[4][4];
    int flashing;
    unsigned stroke, progress;
    int completed, spray_started, active, alternate;
} TargetState;

/* copy_target_model copies the tree at source, siblings included, to
 * *cursor and advances it. size_target_model adds the copy's bytes to *size.
 * each copy has its own Model, Mesh and vertex list. it shares the source's
 * polygon lists, which painting leaves alone. in the original, each never
 * returns on any vertex chunk but a TARGET_XYZ_COLOR or
 * TARGET_XYZ_NORMAL_COLOR one. the port's size_target_model sets *size to 0
 * instead */
void size_target_model(Model *source, unsigned *size);
Model *copy_target_model(Model *source, char **cursor);
/* one syMalloc block holds the TargetState with its points, its volumes and
 * its copy of object's model. the port returns null where the data or the
 * allocation fails */
TargetState *create_target_instance(StageObject *object, int alternate);
/* color each vertex of model, a target's copy, by the stroke paint gives
 * it. vertices of strokes before state's stroke are opaque white, and those
 * of later strokes clear. a vertex of the current stroke fades in over 32
 * units of progress past its threshold. an alternate target paints stroke
 * 25 from the start */
void paint_target_model(TargetState *state, Model *model, TargetPaint *paint);
TargetState *create_standard_target(StageObject *object);
TargetState *create_alternate_target(StageObject *object);
void free_if_nonnull(void *ptr);
/* update_game resets the queues before the task updates and checks them
 * after. between the two, the original takes 10 point queries, 49 contacts
 * and 199 targets. a call for one more never returns. the port takes 10, 50
 * and 200, and drops the rest. the queues copy points. the states and output
 * pointers they keep must stay valid until the check */
void reset_target_queries(void);
void check_target_queries(void);
/* with a point, query_target clears *result and queues the point. with a
 * state, update_target_instance clears *hit and queues the state. a null
 * point or state leaves its output alone. the check sets *result to the
 * last queued target whose bounds hold the point. it sets *hit for each
 * target whose bounds hold any queued point. query_incomplete_target
 * passes over completed targets */
void query_target(Vec3 *point, TargetState **result);
void query_incomplete_target(Vec3 *point, TargetState **result);
void add_target_contact(Vec3 *point);
void update_target_instance(TargetState *state, int *hit);
/* set *result to -1. with a state, also copy reference and queue the
 * state's volumes. the check takes the add_target_contact point nearest
 * reference that lies in any of those volumes. it sets *result to that
 * volume's index and copies the contact into the volume. between resets,
 * one query may carry a state. in the original, any query after that one
 * never returns */
void query_target_volume(Vec3 *reference, TargetState *state, int *result);
void transform_target(TargetState *state);
void refresh_target_paint(TargetState *state);
/* draw player_effect_models[2] at the marker of a target not yet completed,
 * posed at *frame. each draw steps *frame on by one. it returns what
 * effect_target_started does */
int draw_target_effect(TargetState *target, float *frame);
/* whether target has progress or is completed. it returns 0 for a null
 * target */
int effect_target_started(TargetState *target);
void copy_target_point(Vec3 *source, Vec3 *point);

/* the cell placement whose prop a target moves with */
typedef StageObjectPlacement TargetAnchor;

/* find_target_anchor returns the last placement within 20 units of position
 * across the ground, or null. it ignores rotation. target_anchor_transform
 * sets matrix to undo a placement at position and rotation. it ignores
 * target_position and target_rotation */
/* @bug target_anchor_transform turns about Z by -X and about X by -Z. it
 * undoes the placement's rotation only where the X and Z angles are equal */
TargetAnchor *find_target_anchor(Vec3 *position, Angles *rotation);
void target_anchor_transform(float matrix[4][4], Vec3 *position,
                             Angles *rotation, Vec3 *target_position,
                             Angles *target_rotation);

/* while the anchor's prop sways unsettled, target_anchor_matrix returns its
 * ReactiveState and points *matrix at its matrix. otherwise it returns -1
 * and leaves *matrix alone */
int target_anchor_matrix(float (**matrix)[4], TargetAnchor *anchor);

typedef NinjaMaterial TargetColor;

typedef struct {
    Task task;
    TargetState *state;
    StageObject *object;
    TextureList *textures;
    Model *model;
    Motion *motion;
    Vec3 position;
    Angles rotation;
    int hit;
    TargetColor color;
    float frame, flash_timer;
    int required, index;
    TargetAnchor *anchor;
    float (*anchor_matrix)[4];
    float (*transform)[4];
} StageTarget;

/* init_stage_target and init_alternate_target take the target's StageObject
 * as arg. the stage keeps it. destroy_stage_target frees the TargetState and
 * anchor transform they allocate */
void init_stage_target(Task *task, void *arg);
void init_alternate_target(Task *task, void *arg);
void destroy_stage_target(Task *task);
void update_stage_target(Task *task);
void draw_stage_target(Task *task);

typedef struct {
    Task task;
    StageObject **objects;
    int *required;
    int complete;
    int count, completed;
    int required_count, required_completed;
} TargetArea;

typedef struct {
    Task task;
    TargetArea *area[TARGET_AREA_COUNT];
} TargetParent;

/* target_clock counts update_stage_targets' calls, which recount the areas
 * on every fourth. once every area's required targets are complete,
 * update_stage_targets calls targets_complete and sets targets_finished to
 * TARGETS_COMPLETE */
extern unsigned target_clock;
extern int target_status[TARGET_GROUP_COUNT];
extern int targets_finished;
extern TaskCallback targets_complete;
extern int **alternate_targets;

/* group is a StageObject's group less one. the original indexes
 * target_status with any group, and the port ignores one outside 0 to 2 */
void mark_target_complete(int group);
int has_completed_target(int group);
void init_target_area(Task *task);
void update_target_area(Task *task);
void destroy_target_area(Task *task);
/* give the TASK_TARGETS task a TargetArea for area if it has none. start a
 * StageTarget under it for each object of objects[area] that excluded[area]
 * doesn't list. then reset the area's counts. the port skips an object whose
 * task can't be created */
/* @bug where an object's task can't be created, the original writes through
 * the null task */
void start_target_area(Task *parent, StageObject ***objects, int **required,
                       int **excluded, unsigned area);

/* remove the area's target tasks and release its slot. stop_target_areas
 * does so for every area */
void stop_target_area(Task *parent, unsigned area);
void stop_target_areas(Task *parent);

/* index lists end at a negative entry. target_class returns TARGET_EXCLUDED
 * where excluded lists index, TARGET_REQUIRED where only required does, and
 * otherwise TARGET_OPTIONAL. use_alternate_target returns 1 where the stage
 * has a texture group and alternate_targets[area] lists index */
int target_class(int index, int *required, int *excluded);
int use_alternate_target(unsigned area, int index);

/* the object list ends with a null pointer. completion counts walk the
 * live tasks in the area */
int count_targets(StageObject **list);
int count_completed_targets(Task *parent, unsigned area);
int count_completed_required_targets(Task *parent, unsigned area);

/* required_target_total sums the areas' required targets.
 * stage_required_completed sums the required targets update_stage_targets last
 * counted complete. area_required_completed gives that count for one area. the
 * count stops changing once its area is complete. stage_target_active
 * tells whether the area's target index is being painted. area must be
 * below TARGET_AREA_COUNT */
int required_target_total(Task *);
int stage_required_completed(Task *);
int area_required_completed(Task *, int area);
int stage_target_active(int area, int index);
/* the area's index-th required target in task order, or null */
StageTarget *required_target_at(int area, int index);

/* the groups from STAGE_SHIBUYA through STAGE_FINAL. the current group's
 * entry is how many of mission_cell_objects()'s lists find_target_anchor
 * searches */
#define ANCHOR_GROUP_COUNT 4
extern int target_anchor_cell_counts[ANCHOR_GROUP_COUNT];

/* start the final stage's group target number index, which paints a
 * standard TargetState of object */
void create_group_target(Task *task, StageObject *object, int index);

#endif
