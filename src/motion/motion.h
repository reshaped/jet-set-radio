/* a Model is a tree of joints. a motion has a track for each joint, in the
 * tree's preorder. a joint's bind transform is the position, rotation and scale
 * its Model holds. a channel that a track lacks takes the bind transform */
#ifndef JGR_MOTION_H
#define JGR_MOTION_H

#include "runtime.h"
#include "camera/view.h"
#include "draw/matrix.h"

/* Euler angles about x, y and z, in 1/65536 turns */
typedef struct {
    int x, y, z;
} Angles;
typedef struct {
    short x, y, z;
} ShortAngles;
typedef struct {
    float w, x, y, z;
} Quaternion;
typedef struct Model Model;
typedef struct Mesh Mesh;

/* Model.flags, Ninja's NJD_EVAL bits. a unit flag marks that part of the
 * bind transform as the identity, which the draws skip. Ninja's tree draws
 * and the draw_visible_tree functions honor MODEL_HIDE and
 * MODEL_SKIP_CHILDREN, and the motion walkers read neither */
enum {
    MODEL_UNIT_POSITION = 1,
    MODEL_UNIT_ROTATION = 2,
    MODEL_UNIT_SCALE = 4,
    MODEL_HIDE = 8,
    MODEL_SKIP_CHILDREN = 16
};

struct Model {
    unsigned flags;
    Mesh *mesh;
    Vec3 position;
    Angles rotation;
    Vec3 scale;
    Model *child, *sibling;
};

/* one joint's keys in a Motion. channels says which of the three arrays hold
 * keys, and rotations holds keys of the motion's rotation format */
typedef struct {
    unsigned channels;
    Vec3 *positions;
    void *rotations;
    Vec3 *scales;
} MotionTrack;

/* a dense motion: a channel that a track has holds a key for every frame.
 * index is a channel mask, which motion_formats maps to the rotation format
 * of every track */
typedef struct {
    unsigned short index, frames;
    MotionTrack *tracks;
} Motion;
/* the stand-in for a clip a bank lacks. relocate_motion_ref skips it, and
 * unlike 0 it ends no table a rebase walks */
#define UNUSED_MOTION ((Motion *)-1)

/* a sparse motion: every key carries its frame. channels picks one track
 * layout for every joint, by keyframes.h's KEY_TRACK_FORMATS, and
 * interpolation's KEY_INTERPOLATION_MASK bits pick the sampler */
typedef struct {
    void *tracks;
    unsigned frames;
    unsigned short channels, interpolation;
} KeyMotion;

/* where a walker stands in a Motion. track is the current joint's. first and
 * second are the sample's frame rounded down and up. second is 0 past the
 * motion's last frame. weight is how far past first the sample lies. mode is a
 * MeshMode, or a DepthMode under draw_depth_motion */
typedef struct {
    MotionTrack *track;
    unsigned first, second;
    float weight;
    int mode;
} MotionState;

/* the bits of MotionTrack.channels and of a channel mask. the three rotation
 * bits mark Angles, Quaternion and ShortAngles keys */
enum {
    CHANNEL_POSITION = 1,
    CHANNEL_ROTATION = 2,
    CHANNEL_SCALE = 4,
    CHANNEL_QUATERNION = 8,
    CHANNEL_SHORT_ANGLES = 16
};

enum { MOTION_LOOP, MOTION_CLAMP };

/* each adds speed to *frame. MOTION_LOOP wraps the frame around the motion, or
 * around first to last. MOTION_CLAMP holds it at the end it passed. each
 * returns 1 where it held the frame, and otherwise 0. first must be under last,
 * and both must be frames of the motion. on an empty or reversed range the
 * original's wrap never returns */
int advance_motion(Motion *motion, float *frame, float speed, int clamp);
int advance_motion_range(Motion *motion, float *frame, float speed, int clamp,
                         float first, float last);
/* draw model posed by motion at frame, each joint's mesh by mode, a MeshMode.
 * frame must be at least 0 and under motion->frames. it returns 1. the port
 * returns 0 for a motion, frame or mode out of range */
int draw_motion(Model *model, Motion *motion, float frame, int mode);
/* each sets *out to the blend of a and b: a at weight 0, b at 1.
 * interpolate_angles blends each axis's difference as it stands, and
 * interpolate_short_angles the shorter way round the turn. the original's
 * interpolate_quaternion blends component by component. the port's takes the
 * shorter arc and normalizes */
void interpolate_angles(Angles *out, Angles *a, Angles *b, float weight);
void interpolate_quaternion(Quaternion *out, Quaternion *a, Quaternion *b,
                            float weight);
void interpolate_short_angles(Angles *out, ShortAngles *a, ShortAngles *b,
                              float weight);
void interpolate_vector(Vec3 *out, Vec3 *a, Vec3 *b, float weight);

/* the address of key i of base, whose keys are three components of size
 * bytes */
#define MOTION_KEY(type, base, i, size)                                        \
    ((type *)((char *)(base) + (((i) << 1) + (unsigned)(i)) * (size)))
#define vec_at(base, i) MOTION_KEY(Vec3, base, i, sizeof(float))
#define angles_at(base, i) MOTION_KEY(Angles, base, i, sizeof(int))
#define short_angles_at(base, i) MOTION_KEY(ShortAngles, base, i, sizeof(short))

/* a joint of motion_points' list, by its preorder index. count points go
 * through its matrix from src to dst. joint -1 ends a list */
typedef struct {
    short joint, count;
    Vec3 *src, *dst;
} JointPoints;

/* a joint of motion_matrices' list, and the 16 floats its matrix goes to */
typedef struct {
    int joint;
    float (*matrix)[4];
} JointMatrix;

typedef void (*PointWalker)(Model *, MotionState *, JointPoints **, int *);
typedef void (*MatrixWalker)(Model *, MotionState *, JointMatrix **, int *);
typedef void (*MeshRenderer)(Mesh *);
typedef void (*DepthMeshRenderer)(Mesh *, float);
typedef void (*MotionRenderer)(Model *, MotionState *);
typedef void (*DepthRenderer)(Model *, MotionState *, float);

/* motion_formats has an entry for every mask of the five channel bits */
enum { MOTION_INDEX_COUNT = 32 };
/* @bug allocate_motion, copy_motion_frame and copy_motion_pose refuse an
 * index only from this up, so one from MOTION_INDEX_COUNT to 127 reads past
 * motion_formats */
#define MOTION_INDEX_LIMIT 128
/* a motion's rotation format: the type of its tracks' rotation keys.
 * MOTION_NO_FORMAT marks a channel mask that gives none */
enum {
    MOTION_NO_FORMAT = -1,
    MOTION_ANGLES,
    MOTION_QUATERNION,
    MOTION_SHORT,
    MOTION_FORMAT_COUNT
};
/* how a walker draws each joint's mesh, as an index of mesh_renderers.
 * draw_depth_motion takes a DepthMode, an index of depth_mesh_renderers */
enum MeshMode {
    MESH_TOON,
    MESH_EASY,
    MESH_SIMPLE,
    MESH_FULL,
    MESH_MODIFIER,
    MESH_SHADOW, /* the volume the mesh sweeps along the light */
    MESH_ROTATED, /* a modifier volume, turned by mesh_rotation */
    MESH_EASY_OFFSET,
    MESH_SIMPLE_OFFSET,
    MESH_VISIBLE_EASY,
    MESH_VISIBLE_SIMPLE,
    MESH_MODE_COUNT
};
enum DepthMode {
    DEPTH_TOON,
    DEPTH_EASY,
    DEPTH_SIMPLE,
    DEPTH_FULL,
    DEPTH_MODE_COUNT
};
/* the rotation format of each channel mask. the empty mask and a mask with two
 * rotation bits give MOTION_NO_FORMAT */
extern int motion_formats[MOTION_INDEX_COUNT];
/* @bug the walkers of motion_points, motion_render_points and motion_matrices
 * give the quaternion format the Angles walker, which reads no quaternion
 * keys. motion_renderers gives it draw_motion_quaternion */
extern PointWalker point_walkers[MOTION_FORMAT_COUNT];
extern PointWalker render_point_walkers[MOTION_FORMAT_COUNT];
extern MatrixWalker matrix_walkers[MOTION_FORMAT_COUNT];
/* the mesh draw of each MeshMode and of each DepthMode. then the walkers of
 * draw_motion and of draw_depth_motion, by rotation format */
extern MeshRenderer mesh_renderers[MESH_MODE_COUNT];
extern DepthMeshRenderer depth_mesh_renderers[DEPTH_MODE_COUNT];
extern MotionRenderer motion_renderers[MOTION_FORMAT_COUNT];
extern DepthRenderer depth_renderers[MOTION_FORMAT_COUNT];

/* motion_points poses model by motion at frame, and draws nothing. it takes
 * each listed joint's points through the current matrix at that joint. *targets
 * lists the joints in ascending preorder, ending with joint -1.
 * motion_render_points does the same as it draws the model by mode, a MeshMode.
 * both return 1 and leave *targets as it was. the port returns 0 for a null
 * list, and for a motion or frame out of range */
int motion_points(Model *model, Motion *motion, float frame,
                  JointPoints **targets);
int motion_render_points(Model *model, Motion *motion, float frame, int mode,
                         JointPoints **targets);
/* copy the current matrix at each joint that targets lists, as motion_points
 * takes points. it returns as motion_points does */
int motion_matrices(Model *model, Motion *motion, float frame,
                    JointMatrix *targets);
/* draw as draw_motion does, with mode a DepthMode. each projected vertex's
 * inverse_z is divided by -depth, the argument, before its polygons are sent.
 * depth must not be 0 */
int draw_depth_motion(Model *model, Motion *motion, float frame, int mode,
                      float depth);
/* Ninja's motion getters. njSetCnkCurrentMotion makes motion at frame the one
 * the getters read. it does nothing for a frame of motion->frames or more. the
 * getters give the position and the rotation of the motion's first joint.
 * spline is 1 to blend the position as a spline, and 0 for linear. the
 * rotation's blend is linear either way */
void njSetCnkCurrentMotion(KeyMotion *motion, float frame);
void njGetCnkMotionTranslate(Vec3 *position, int spline);
void njGetCnkMotionRotate(Angles *rotation, int spline);
/* Ninja's tree draws. the Object calls draw model in its bind pose. the Motion
 * calls draw it posed by motion at frame */
void njCnkEasyDrawObject(Model *model);
void njCnkModDrawObject(Model *model);
void njCnkEasyDrawMotion(Model *model, KeyMotion *motion, float frame);
void njCnkSimpleDrawMotion(Model *model, KeyMotion *motion, float frame);
void njCnkSimpleDrawObject(Model *model);
/* draw model posed by motion at frame through Ninja's Easy draw. it draws from
 * a unit matrix, not the current one. the model stands at points[0], aimed
 * along the vector from points[1] to it and rolled half a turn. the draw leaves
 * Ninja's 3D control flags 0. a null motion draws nothing */
/* @bug the original aims the model by unset angles where the points lie under
 * 0.1 apart in x and z. the port aims it by zero angles there */
void draw_directed_motion(Model *model, Motion *motion, Vec3 *points,
                          float frame);
/* each draws with every projected vertex moved. x and y are added to its screen
 * position, and z is taken off its depth. draw_motion_offset draws through
 * Ninja's Simple draw, and the other two through its Easy draw.
 * draw_easy_model_offset draws model's bind pose, ignoring its unit flags */
void draw_motion_offset(Model *model, Motion *motion, float frame, float x,
                        float y, float z);
void draw_easy_model_offset(Model *model, float x, float y, float z);
void draw_easy_motion_offset(Model *model, Motion *motion, float frame, float x,
                             float y, float z);

/* Ninja's matrix functions, declared with the game's types. a null matrix is
 * the current one */
int njInvertMatrix(NinjaMatrix *matrix);
void njCalcPoints(void *matrix, Vec3 *src, Vec3 *dst, int count);
/* njFraction is Ninja's: the fractional part of value, signed as value is */
float njFraction(float value);
float floorf(float value);
/* each applies one channel of a joint to the current matrix. where state->track
 * has the channel, each applies the blend of its keys at state's sample.
 * otherwise each applies the joint's bind transform, unless the joint's unit
 * flag is set */
void apply_position(Model *model, Vec3 *keys, MotionState *state);
void apply_rotation(Model *model, Angles *keys, MotionState *state);
void apply_scale(Model *model, Vec3 *keys, MotionState *state);
void apply_quaternion(Model *model, Quaternion *keys, MotionState *state);
void apply_short_rotation(Model *model, ShortAngles *keys, MotionState *state);

/* Ninja's joint transforms of the current matrix. the Dreamcast port inlines
 * them through sh4zam's XMTRX functions, and every other build calls Ninja's
 * own. njRotateEx turns a point about x, y and z in that order. with order
 * above 0 it turns about z, x and y. njQuaternionEx takes a unit quaternion */
#if defined(DREAMCAST) && defined(NONMATCHING)
#include <sh4zam/shz_quat.h>
#include <sh4zam/shz_xmtrx.h>
#ifndef njRotateEx
void njRotateEx(Angles *rotation, int order);
static inline __attribute__((always_inline, flatten)) void
zam_src_njRotateEx(Angles *rotation, int order)
{
    uint16_t x = (uint16_t)rotation->x;
    uint16_t y = (uint16_t)rotation->y;
    uint16_t z = (uint16_t)rotation->z;

    if ((x | y | z) == 0) {
        return;
    }
    if ((y | z) == 0) {
        shz_xmtrx_rotate_x_u16(x);
    } else if ((x | z) == 0) {
        shz_xmtrx_rotate_y_u16(y);
    } else if ((x | y) == 0) {
        shz_xmtrx_rotate_z_u16(z);
    } else if (order > 0) {
        shz_xmtrx_rotate_yxz_u16(y, x, z);
    } else {
        shz_xmtrx_rotate_zyx_u16(z, y, x);
    }
}
#define njRotateEx(rotation, order) zam_src_njRotateEx(rotation, order)
#endif
#ifndef njTranslateEx
void njTranslateEx(Vec3 *position);
static inline __attribute__((always_inline)) void
zam_src_njTranslateEx(Vec3 *position)
{
    shz_xmtrx_translate(position->x, position->y, position->z);
}
#define njTranslateEx(position) zam_src_njTranslateEx(position)
#endif
#ifndef njScaleEx
void njScaleEx(Vec3 *scale);
static inline __attribute__((always_inline)) void zam_src_njScaleEx(Vec3 *scale)
{
    shz_xmtrx_scale(scale->x, scale->y, scale->z);
}
#define njScaleEx(scale) zam_src_njScaleEx(scale)
#endif
#ifndef njQuaternionEx
void njQuaternionEx(Quaternion *rotation);
static inline __attribute__((always_inline)) void
zam_src_njQuaternionEx(Quaternion *rotation)
{
    shz_xmtrx_rotate_quat(
        shz_quat_init(rotation->w, rotation->x, rotation->y, rotation->z));
}
#define njQuaternionEx(rotation) zam_src_njQuaternionEx(rotation)
#endif
#else
void njRotateEx(Angles *rotation, int order);
void njTranslateEx(Vec3 *position);
void njScaleEx(Vec3 *scale);
void njQuaternionEx(Quaternion *rotation);
#endif

#endif
