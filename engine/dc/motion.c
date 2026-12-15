/* the task matrices and skater poses the midpoint picture draws.
 * port_midpoint writes each blended matrix into its task. it points each
 * skater at a pose in this file's buffers, and port_restore undoes both. the
 * game's motions aren't written */
#include <sh4zam/shz_matrix.h>
#include <sh4zam/shz_quat.h>
#include <sh4zam/shz_mem.h>
#include "port.h"
#include "motion/allocate.h"
#include "player/player.h"

/* port_capture keeps poses for at most MAX_SKATERS skaters, with MAX_JOINTS
 * joints among them. ATTACHMENT_JOINT is the head, which a skater's
 * auxiliary model follows. ROTATION_CHANNELS masks a track's rotation
 * encoding */
enum {
    MAX_SKATERS = 8,
    MAX_JOINTS = 384,
    ATTACHMENT_JOINT = 11,
    ROTATION_CHANNELS =
        CHANNEL_SHORT_ANGLES | CHANNEL_ROTATION | CHANNEL_QUATERNION
};

typedef struct {
    Vec3 position, scale;
    union {
        Angles angles;
        ShortAngles packed;
        Quaternion quaternion;
    };
} JointKey;

/* a skater's pose at capture. the game can rewrite source in place. tracks
 * and midpoint.index keep its track array and channel mask, which blend_pose
 * checks before it reads keys. midpoint is the one-frame pose the midpoint
 * picture draws. attachment holds the skater's joint_matrix while
 * attachment_saved is set */
typedef struct {
    Model *model;
    Motion *source, midpoint;
    const MotionTrack *tracks;
    JointKey *keys;
    unsigned count;
    int attachment_saved;
    float attachment[4][4];
} PoseSnapshot;

/* tools/gcc.py compiles the port with -fpack-struct=4, which caps a member's
 * alignment at 4. packing to 16 lets matrix keep shz_mat4x4_t's alignment,
 * which the assert on _Alignof(TaskSnapshot) checks */
#pragma pack(push, 16)
typedef struct {
    shz_mat4x4_t matrix;
    Task *owner;
    TaskCallback draw;
    int slot;
    PoseSnapshot *pose;
} TaskSnapshot;
#pragma pack(pop)

_Static_assert(sizeof(((Task *)0)->matrix) == sizeof(shz_mat4x4_t),
               "Task and SH4ZAM matrix sizes must match");
_Static_assert(sizeof(((Task *)0)->matrix[0]) == sizeof(shz_vec4_t),
               "Task matrix rows must hold one SH4ZAM vector");
_Static_assert(_Alignof(TaskSnapshot) >= _Alignof(shz_mat4x4_t),
               "TaskSnapshot must preserve SH4ZAM matrix alignment");

static TaskSnapshot movers[TASK_COUNT];
static PoseSnapshot poses[MAX_SKATERS];
static MotionTrack tracks[MAX_JOINTS];
static JointKey keys[MAX_JOINTS];
static unsigned pose_count, joint_count, mover_count;

Vec3 port_halfway(Vec3 a, Vec3 b)
{
    shz_vec3_t p = shz_vec3_lerp(shz_vec3_init(a.x, a.y, a.z),
                                 shz_vec3_init(b.x, b.y, b.z), 0.5F);
    return (Vec3){p.x, p.y, p.z};
}

int port_half_angle(int a, int b)
{
    /* the difference wraps to a short, so it goes the short way */
    int first = (short)a;
    return first + (short)((short)b - first) / 2;
}

static PoseSnapshot *capture_pose(const Player *player)
{
    Motion *source = player->current_pose;
    if (!source || !source->tracks || source->frames != 1 ||
        pose_count == MAX_SKATERS || !player->model) {
        return 0;
    }
    unsigned count = 0;
    /* the pose has a track for each of the model's nodes */
    count_joints(player->model, &count);
    /* a skater whose joints don't fit in what's left of keys gets no pose.
     * only its matrix blends */
    if (count > MAX_JOINTS - joint_count) {
        return 0;
    }
    PoseSnapshot *pose = &poses[pose_count++];
    pose->model = player->model;
    pose->source = source;
    pose->tracks = source->tracks;
    pose->midpoint = (Motion){source->index, 1, tracks + joint_count};
    pose->keys = keys + joint_count;
    pose->count = count;
    joint_count += count;
    for (unsigned i = 0; i < count; ++i) {
        const MotionTrack *track = &source->tracks[i];
        JointKey *key = &pose->keys[i];
        unsigned flags = track->channels;
        pose->midpoint.tracks[i].channels = flags;
        if (flags & CHANNEL_POSITION) {
            key->position = *track->positions;
        }
        if (flags & CHANNEL_SCALE) {
            key->scale = *track->scales;
        }
        unsigned rotation = flags & ROTATION_CHANNELS;
        if (rotation == CHANNEL_SHORT_ANGLES) {
            key->packed = *(const ShortAngles *)track->rotations;
        } else if (rotation == CHANNEL_QUATERNION) {
            key->quaternion = *(const Quaternion *)track->rotations;
        } else if (rotation == CHANNEL_ROTATION) {
            key->angles = *(const Angles *)track->rotations;
        }
    }
    return pose;
}

static void blend_joint(MotionTrack *out, const MotionTrack *current,
                        JointKey *key)
{
    /* only a channel on both at capture and in current blends. out holds the
     * channels at capture. it becomes current, with the blended keys */
    unsigned shared = out->channels & current->channels;
    unsigned rotation = out->channels & ROTATION_CHANNELS;
    *out = *current;
    if (shared & CHANNEL_POSITION) {
        key->position = port_halfway(key->position, *current->positions);
        out->positions = &key->position;
    }
    if (shared & CHANNEL_SCALE) {
        key->scale = port_halfway(key->scale, *current->scales);
        out->scales = &key->scale;
    }
    /* key holds a rotation in the encoding it had at capture. a rotation that
     * current encodes another way doesn't blend, since the keys differ in
     * size */
    if (rotation != (current->channels & ROTATION_CHANNELS)) {
        return;
    }
    if (rotation == CHANNEL_SHORT_ANGLES) {
        ShortAngles *a = &key->packed;
        const ShortAngles *b = current->rotations;
        a->x = port_half_angle(a->x, b->x);
        a->y = port_half_angle(a->y, b->y);
        a->z = port_half_angle(a->z, b->z);
        out->rotations = a;
    } else if (rotation == CHANNEL_QUATERNION) {
        Quaternion *a = &key->quaternion;
        const Quaternion *b = current->rotations;
        shz_quat_t q =
            shz_quat_nlerp(shz_quat_init(a->w, a->x, a->y, a->z),
                           shz_quat_init(b->w, b->x, b->y, b->z), 0.5F);
        *a = (Quaternion){q.w, q.x, q.y, q.z};
        out->rotations = a;
    } else if (rotation == CHANNEL_ROTATION) {
        Angles *a = &key->angles;
        const Angles *b = current->rotations;
        a->x = port_half_angle(a->x, b->x);
        a->y = port_half_angle(a->y, b->y);
        a->z = port_half_angle(a->z, b->z);
        out->rotations = a;
    }
}

/* the auxiliary model draws at joint_matrix, the head's matrix in model
 * space. sample_attachment takes it again from the blended pose, so the model
 * follows the blended head. it returns whether it did. if so, attachment
 * holds the old joint_matrix for port_restore. the auxiliary model's own
 * frame doesn't blend, since its scale keys switch between overlapping face
 * meshes */
static int sample_attachment(Player *player, PoseSnapshot *pose)
{
    if (!player->aux_model || player->aux_motion < 0 ||
        (player->flags & PLAYER_FORCE_FAR_MODEL) ||
        pose->count <= ATTACHMENT_JOINT || !njPushMatrixEx()) {
        return 0;
    }
    JointMatrix joints[] = {{ATTACHMENT_JOINT, player->joint_matrix}, {-1, 0}};
    shz_memcpy4(pose->attachment, player->joint_matrix,
                sizeof pose->attachment);
    njUnitMatrix(0);
    int sampled =
        motion_matrices(player->model, player->current_pose, 0, joints);
    njPopMatrixEx();
    return sampled;
}

static int blend_pose(Player *player, PoseSnapshot *pose)
{
    const Motion *current = player->current_pose;
    if (player->model != pose->model || current != pose->source ||
        current->tracks != pose->tracks ||
        current->index != pose->midpoint.index || current->frames != 1) {
        return 0;
    }
    for (unsigned i = 0; i < pose->count; ++i) {
        blend_joint(&pose->midpoint.tracks[i], &current->tracks[i],
                    &pose->keys[i]);
    }
    player->current_pose = &pose->midpoint;
    pose->attachment_saved = sample_attachment(player, pose);
    return 1;
}

/* whether m's basis is a rotation, within rounding. blend_matrix blends only
 * the position when either matrix's isn't */
static int is_rigid(const shz_mat4x4_t *m)
{
    const float dot_tolerance = .002F;
    const float cross_tolerance = .000004F;
    shz_vec3_t x = m->left.xyz, y = m->up.xyz, z = m->forward.xyz;
    return m->left.w == 0 && m->up.w == 0 && m->forward.w == 0 &&
           __builtin_fabsf(shz_vec3_dot(x, x) - 1) < dot_tolerance &&
           __builtin_fabsf(shz_vec3_dot(y, y) - 1) < dot_tolerance &&
           __builtin_fabsf(shz_vec3_dot(x, y)) < dot_tolerance &&
           shz_vec3_distance_sqr(shz_vec3_cross(x, y), z) < cross_tolerance;
}

static int blend_matrix(TaskSnapshot *mover)
{
    shz_mat4x4_t previous = mover->matrix;
    shz_mat4x4_t *current = &mover->matrix;
    float (*matrix)[4] = mover->owner->matrix;
    /* this copy replaces the matrix at capture in mover->matrix with the
     * current one, which port_restore puts back. a task's matrix is only
     * 4-byte aligned, hence shz_memcpy4 */
    shz_memcpy4(current, matrix, sizeof *current);
    if (shz_vec3_distance_sqr(previous.pos.xyz, current->pos.xyz) >=
        CUT_DISTANCE * CUT_DISTANCE) {
        return 0;
    }
    /* halfway takes previous's position before the rotation's blend
     * overwrites previous */
    shz_vec4_t halfway = shz_vec4_lerp(previous.pos, current->pos, .5F);
    if ((!shz_vec3_equal(previous.left.xyz, current->left.xyz) ||
         !shz_vec3_equal(previous.up.xyz, current->up.xyz) ||
         !shz_vec3_equal(previous.forward.xyz, current->forward.xyz)) &&
        is_rigid(&previous) && is_rigid(current)) {
        shz_quat_t q = shz_quat_nlerp(shz_mat4x4_to_quat(&previous),
                                      shz_mat4x4_to_quat(current), .5F);
        shz_mat4x4_set_rotation_quat(&previous, q);
        shz_memcpy4(matrix, previous.elem2D, 3 * sizeof *matrix);
    }
    shz_memcpy4(matrix[3], &halfway, sizeof halfway);
    return 1;
}

void port_capture(void)
{
    pose_count = joint_count = mover_count = 0;
    for (int slot = 0; slot < TASK_COUNT; ++slot) {
        Task *task = tasks[slot];
        if (task && task->draw &&
            (task->flags & (TASK_NEW | TASK_MATRIX)) == TASK_MATRIX) {
            TaskSnapshot *mover = &movers[mover_count++];
            mover->owner = task;
            mover->slot = slot;
            mover->draw = task->draw;
            mover->pose = task->draw == (TaskCallback)draw_player
                              ? capture_pose((Player *)task)
                              : 0;
            shz_memcpy4(&mover->matrix, task->matrix, sizeof mover->matrix);
        }
    }
}

/* a new task in a slot can have the old one's address and draw callback. so
 * neither tells the two apart. unlink_task sets task_used for its task's
 * slot until the next tick, and such a slot doesn't blend */
void port_midpoint(void)
{
    for (unsigned i = 0; i < mover_count; ++i) {
        TaskSnapshot *mover = &movers[i];
        Task *task = tasks[mover->slot];
        if (task_used[mover->slot] || task != mover->owner ||
            task->draw != mover->draw ||
            (task->flags & (TASK_MATRIX | TASK_NEW)) != TASK_MATRIX ||
            !blend_matrix(mover)) {
            mover->owner = 0;
        } else if (mover->pose && !blend_pose((Player *)task, mover->pose)) {
            mover->pose = 0;
        }
    }
}

void port_restore(void)
{
    for (unsigned i = 0; i < mover_count; ++i) {
        TaskSnapshot *mover = &movers[i];
        if (mover->owner && tasks[mover->slot] == mover->owner &&
            !task_used[mover->slot]) {
            shz_memcpy4(mover->owner->matrix, &mover->matrix,
                        sizeof mover->matrix);
            if (mover->pose) {
                Player *player = (Player *)mover->owner;
                PoseSnapshot *pose = mover->pose;
                player->current_pose = pose->source;
                if (pose->attachment_saved) {
                    shz_memcpy4(player->joint_matrix, pose->attachment,
                                sizeof pose->attachment);
                }
            }
        }
    }
}
