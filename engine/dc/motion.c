/* the task matrices and skater poses the midpoint picture draws.
 * port_midpoint writes each blended matrix into its task. it points each
 * skater at a pose in this file's buffers, and port_restore undoes both. the
 * game's motions aren't written */
/* GCC may rewrite reciprocal normalization across the software quaternion
 * conversion. Keep the host midpoint reference independent of that rewrite. */
#if defined(__GNUC__) && !defined(__clang__) && !defined(__sh__)
#pragma GCC optimize("no-reciprocal-math")
#endif
#include <sh4zam/shz_matrix.h>
#include <sh4zam/shz_quat.h>
#include <sh4zam/shz_mem.h>
#include "port.h"
#include "motion/allocate.h"
#include "player/player.h"
#if defined(DREAMCAST) && SHINE_SCENERY
#include "enemy/pedestrians/npc_route.h"
#include "motion/math.h"
#include "stages/spawn_task.h"
#endif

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
    unsigned count, mover;
    int attachment_saved;
    float attachment[4][4];
} PoseSnapshot;

/* Keep the two cache lines of a matrix together. The producer list can
 * check identity without fetching the old transform. */
typedef struct {
    TaskCallback draw;
    short slot;
#if defined(DREAMCAST) && SHINE_SCENERY
    unsigned short generation;
#else
    Task *owner;
#endif
} TaskSnapshot;

_Static_assert(TASK_COUNT <= 32767, "task slots must fit in a short");
_Static_assert(sizeof(((Task *)0)->matrix) == sizeof(shz_mat4x4_t),
               "Task and SH4ZAM matrix sizes must match");
_Static_assert(sizeof(((Task *)0)->matrix[0]) == sizeof(shz_vec4_t),
               "Task matrix rows must hold one SH4ZAM vector");

static _Alignas(32) shz_mat4x4_t matrices[TASK_COUNT];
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
            const ShortAngles *a = track->rotations;
            key->packed.x = a->x;
            key->packed.y = a->y;
            key->packed.z = a->z;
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
    shz_memcpy4_16(pose->attachment, player->joint_matrix);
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

/* Compare the stored bits, including signed zero. The snapshot doubles as
 * the final draw's restore buffer, so even a tiny movement must be saved. */
static int same_row(const void *a, const void *b)
{
    const shz_alias_uint32_t *left = a, *right = b;
    return ((left[0] ^ right[0]) | (left[1] ^ right[1]) | (left[2] ^ right[2]) |
            (left[3] ^ right[3])) == 0;
}

static void blend_rotation(shz_mat4x4_t *current, float matrix[4][4])
{
    shz_mat4x4_t previous = *current;
    /* Task matrices have only four-byte alignment. */
    shz_memcpy4_16(current, matrix);
    if ((!shz_vec3_equal(previous.left.xyz, current->left.xyz) ||
         !shz_vec3_equal(previous.up.xyz, current->up.xyz) ||
         !shz_vec3_equal(previous.forward.xyz, current->forward.xyz)) &&
        is_rigid(&previous) && is_rigid(current)) {
        shz_quat_t q = shz_quat_nlerp(shz_mat4x4_to_quat(&previous),
                                      shz_mat4x4_to_quat(current), .5F);
        shz_mat4x4_set_rotation_quat(&previous, q);
        shz_memcpy4(matrix, previous.elem2D, 3 * sizeof *matrix);
    }
}

static int blend_matrix(shz_mat4x4_t *saved, Task *task)
{
    float (*matrix)[4] = task->matrix;
    int fixed_basis = same_row(&saved->left, matrix[0]) &&
                      same_row(&saved->up, matrix[1]) &&
                      same_row(&saved->forward, matrix[2]);
    if (fixed_basis && same_row(&saved->pos, matrix[3])) {
        /* A stationary skater can still be changing pose. */
        return 1;
    }
    shz_vec4_t position =
        shz_vec4_init(matrix[3][0], matrix[3][1], matrix[3][2], matrix[3][3]);
    if (shz_vec3_distance_sqr(saved->pos.xyz, position.xyz) >=
        CUT_DISTANCE * CUT_DISTANCE) {
        return 0;
    }
    shz_vec4_t halfway = shz_vec4_lerp(saved->pos, position, .5F);
    if (fixed_basis) {
        saved->pos = position;
    } else {
        blend_rotation(saved, matrix);
    }
    shz_memcpy4(matrix[3], &halfway, sizeof halfway);
    return 1;
}

#if defined(DREAMCAST) && SHINE_SCENERY
static int moving_spawn(const SpawnTask *child)
{
    KeyMotion *motion = child->motion;
    return child->state == SPAWN_PLAY && !child->pulse && motion &&
           motion->tracks && motion->frames > 1 &&
           motion->channels == (CHANNEL_POSITION | CHANNEL_ROTATION) &&
           !(motion->interpolation & KEY_INTERPOLATION_MASK);
}

static void capture_spawn(SpawnTask *child)
{
    KeyMotion *motion = child->motion;
    child->sample.half = 0;
    if (!moving_spawn(child)) {
        child->sample.motion = 0;
        return;
    }
    child->sample.model = child->model;
    child->sample.motion = motion;
    child->sample.tracks = motion->tracks;
    child->sample.frames = motion->frames;
    child->sample.frame = child->frame;
}

static void blend_spawn(SpawnTask *child)
{
    KeyMotion *motion = child->motion;
    float before = child->sample.frame;
    float after = child->frame;
    /* Both Shibuya roads restart at the other end of town. A wrap,
     * a stopped task or a changed model uses the current phase. */
    if (!moving_spawn(child) || motion != child->sample.motion ||
        motion->tracks != child->sample.tracks ||
        motion->frames != child->sample.frames ||
        child->model != child->sample.model || !finite_float(before) ||
        !finite_float(after) || !finite_float(child->speed) || before < 0 ||
        after <= before || after > motion->frames - 1 ||
        after != before + child->speed) {
        return;
    }
    child->sample.frame = (before + after) * 0.5F;
    child->sample.half = 1;
}

static int is_pedestrian(TaskCallback draw)
{
    return draw == draw_npc || draw == draw_alt_npc;
}

static void capture_pedestrian(RouteNpc *npc)
{
    Motion *motion = npc->motion;
    npc->sample.half = 0;
    npc->sample.motion = 0;
    if (!motion || !motion->tracks || npc->frame >= motion->frames ||
        (npc->flags & (NPC_HIDDEN | NPC_CULLED))) {
        return;
    }
    npc->sample.model = npc->model;
    npc->sample.motion = motion;
    npc->sample.tracks = motion->tracks;
    npc->sample.index = motion->index;
    npc->sample.frames = motion->frames;
    npc->sample.frame = npc->frame;
    npc->sample.state = npc->state;
    npc->sample.yaw = npc->yaw;
}

static void blend_pedestrian(RouteNpc *npc)
{
    Motion *motion = npc->motion;
    if (!motion || motion != npc->sample.motion ||
        motion->tracks != npc->sample.tracks ||
        motion->index != npc->sample.index ||
        motion->frames != npc->sample.frames || motion->frames < 2 ||
        npc->model != npc->sample.model || npc->state != npc->sample.state ||
        npc->state < NPC_WALK || npc->state > NPC_FALLEN ||
        npc->state == NPC_START_REACTION || npc->frame >= motion->frames ||
        (npc->flags & NPC_HIDDEN)) {
        return;
    }

    /* Only these states advance with loop_npc_motion. A reset to frame
     * zero in any other state is a cut. */
    unsigned next = npc->sample.frame + 1;
    if (next == motion->frames &&
        (npc->state == NPC_WALK || npc->state == NPC_IDLE_LOOP ||
         npc->state == NPC_FALLEN ||
         (npc->state == NPC_REACT && npc->task.draw == draw_alt_npc))) {
        next = 0;
    }
    if (next == npc->frame) {
        npc->sample.half = 1;
        npc->sample.yaw = port_half_angle(npc->sample.yaw, npc->yaw);
    }
}
#endif

void port_capture(void)
{
    pose_count = joint_count = mover_count = 0;
#if defined(DREAMCAST) && SHINE_SCENERY
    for (unsigned i = 0; i < port_task_count; ++i) {
        int slot = port_task_slots[i];
#else
    for (int slot = 0; slot < TASK_COUNT; ++slot) {
#endif
        Task *task = tasks[slot];
        if (!task || !task->draw ||
            (task->flags & (TASK_NEW | TASK_MATRIX | TASK_AT_REST)) !=
                TASK_MATRIX) {
            continue;
        }
        TaskSnapshot *mover = &movers[mover_count];
        mover->slot = slot;
        mover->draw = task->draw;
#if defined(DREAMCAST) && SHINE_SCENERY
        mover->generation = port_task_generation[slot];
        if (is_pedestrian(task->draw)) {
            capture_pedestrian(NPC(task));
        } else if (task->draw == (TaskCallback)draw_stage_spawn) {
            capture_spawn((SpawnTask *)task);
        }
#else
        mover->owner = task;
#endif
        if (task->draw == (TaskCallback)draw_player) {
            PoseSnapshot *pose = capture_pose((Player *)task);
            if (pose) {
                pose->mover = mover_count;
            }
        }
        shz_memcpy4_16(&matrices[mover_count++], task->matrix);
    }
}

/* task_used stays set even if a slot is recycled enough times in one
 * tick to wrap its generation. */
static Task *snapshot_owner(const TaskSnapshot *mover)
{
    int slot = mover->slot;
    if (slot < 0 || task_used[slot]) {
        return 0;
    }
#if defined(DREAMCAST) && SHINE_SCENERY
    return port_task_generation[slot] == mover->generation ? tasks[slot] : 0;
#else
    return tasks[slot] == mover->owner ? mover->owner : 0;
#endif
}

void port_midpoint(void)
{
    for (unsigned i = 0; i < mover_count; ++i) {
        TaskSnapshot *mover = &movers[i];
        Task *task = snapshot_owner(mover);
        if (!task || task->draw != mover->draw ||
            (task->flags & (TASK_MATRIX | TASK_NEW)) != TASK_MATRIX ||
            !blend_matrix(&matrices[i], task)) {
            mover->slot = -1;
            continue;
        }
#if defined(DREAMCAST) && SHINE_SCENERY
        if (is_pedestrian(mover->draw)) {
            blend_pedestrian(NPC(task));
        } else if (mover->draw == (TaskCallback)draw_stage_spawn) {
            blend_spawn((SpawnTask *)task);
        }
#endif
    }
    for (unsigned i = 0; i < pose_count; ++i) {
        PoseSnapshot *pose = &poses[i];
        Player *player = (Player *)snapshot_owner(&movers[pose->mover]);
        if (!player || !blend_pose(player, pose)) {
            pose->source = 0;
        }
    }
}

void port_restore(void)
{
    for (unsigned i = 0; i < mover_count; ++i) {
        Task *task = snapshot_owner(&movers[i]);
        if (task) {
            shz_memcpy4_16(task->matrix, &matrices[i]);
#if defined(DREAMCAST) && SHINE_SCENERY
            if (is_pedestrian(movers[i].draw)) {
                NPC(task)->sample.half = 0;
            } else if (movers[i].draw == (TaskCallback)draw_stage_spawn) {
                ((SpawnTask *)task)->sample.half = 0;
            }
#endif
        }
    }
    for (unsigned i = 0; i < pose_count; ++i) {
        PoseSnapshot *pose = &poses[i];
        Player *player = (Player *)snapshot_owner(&movers[pose->mover]);
        if (pose->source && player) {
            player->current_pose = pose->source;
            if (pose->attachment_saved) {
                shz_memcpy4_16(player->joint_matrix, pose->attachment);
            }
        }
    }
}
