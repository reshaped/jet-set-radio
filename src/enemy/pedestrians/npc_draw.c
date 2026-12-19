#include "timing.h"
#include "enemy/enemy_resources.h"
#include "enemy/enemy_tracking.h"
#include "draw/ninja_state.h"
#include "motion/math.h"
#include "enemy/pedestrians/npc_route.h"
#include "draw/material.h"
#if defined(DREAMCAST) && SHINE_SCENERY
#include "midpoint.h"
#ifdef __sh__
#include "crowd.h"
#include "motion/mesh.h"
_Bool scene_wall_hides_sphere(float cx, float cy, float cz, float radius);
#endif
#endif

/* update_npc records at most NPC_RECORD_LIMIT NPCs between draws, each within
 * NPC_RECORD_RANGE decimetres of the skater */
#define NPC_RECORD_LIMIT 30
#define NPC_RECORD_RANGE 200.0F

#ifdef NONMATCHING
/* A culled pedestrian stays put until a draw clears NPC_CULLED. Reactions
 * and resets can move even off screen. Keep running the state, sound and
 * replay updates in either case. */
static void place_npc(Task *task)
{
    RouteNpc *npc = NPC(task);
    Task *group = task->parent;
    unsigned flags = task->flags;
    task->flags = (flags | TASK_MATRIX) & ~TASK_AT_REST;
    if ((npc->flags & NPC_CULLED) && npc->state >= NPC_WAIT_SPAWN &&
        npc->state <= NPC_IDLE_LOOP && !task->work && !(flags & TASK_NEW) &&
        group && group->update == update_npc_group && group->parent &&
        group->parent->id == TASK_EVENT_SLOTS) {
        task->flags |= TASK_AT_REST;
        if (flags & TASK_AT_REST) {
            return;
        }
    }
    njPushMatrixEx();
    njTranslateEx(&npc->position);
    rotate_y(npc->yaw);
    njGetMatrix(MATRIX_ARG(task->matrix));
    njPopMatrixEx();
}
#endif

void update_npc(Task *task)
{
    RouteNpc *npc = NPC(task);
    if (npc->sound) {
        if (npc->sound->finished) {
            delete_task(&npc->sound->task);
            npc->sound = 0;
        } else {
            position_effect(npc->sound, &npc->position);
        }
    }
    npc->distance = njDistanceP2P(&npc->position, &npc->player->position);
    if (!(npc->flags & (NPC_CULLED | NPC_HIDDEN))) {
        if (npc->state >= NPC_REACT) {
            move_route_npc(task);
        }
        if (npc->state != NPC_REACT) {
            npc->yaw = npc->rotation.y;
        }
        if (npc->state > NPC_WAIT_SPAWN && npc->state != NPC_REACT &&
            (try_npc_player_dodge(task) || try_npc_group_dodge(task))) {
            npc->state = NPC_START_REACTION;
        }
    }
    npc_route_states[npc->state](task);
    update_npc_repeat_sound(task);
#ifdef NONMATCHING
    place_npc(task);
#else
    njPushMatrixEx();
    njTranslateEx(&npc->position);
    rotate_y(npc->yaw);
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
    njPopMatrixEx();
#endif
    if (npc_command_count < NPC_RECORD_LIMIT &&
        npc->distance < NPC_RECORD_RANGE) {
        create_command(task, draw_npc_command, init_npc_command, 0,
                       sizeof(NpcCommand));
        ++npc_command_count;
    }
}

#ifdef NONMATCHING
/* The next update uses the last completed view to decide whether to move,
 * dodge and play sounds. Keep the midpoint's fade distance local. */
static int draw_view(Task *task, float *depth)
{
    RouteNpc *npc = NPC(task);
#if defined(DREAMCAST) && SHINE_SCENERY
    float previous = npc->depth;
#endif
    int view = npc_visibility(task);
    *depth = npc->depth;
#if defined(DREAMCAST) && SHINE_SCENERY
    if (port_is_midpoint()) {
        npc->depth = previous;
        return npc->flags & NPC_HIDDEN ? NPC_VIEW_NONE : view;
    }
#endif
    if (!view) {
        npc->flags |= NPC_CULLED;
        return NPC_VIEW_NONE;
    }
    task->flags &= ~TASK_AT_REST;
    npc->flags &= ~NPC_CULLED;
    return npc->flags & NPC_HIDDEN ? NPC_VIEW_NONE : view;
}
#define VIEW_DEPTH(task) depth
#else
#define VIEW_DEPTH(task) NPC(task)->depth
#endif

#if defined(DREAMCAST) && SHINE_SCENERY
static inline void walk_npc_pose(RouteNpc *npc, int mode)
{
    if (npc->sample.half) {
        draw_motion(npc->model, npc->motion, npc->sample.frame + 0.5F, mode);
    } else {
        draw_motion_frame(npc->model, npc->motion, npc->frame, mode);
    }
}

#ifdef __sh__
static inline int half_turn(short a, short b)
{
    return a + (short)(b - a) / 2;
}

/* The two views use the same baked walk. Keys remain in the stage's
 * resident bank. Only the first child of a branch saves its parent.
 * Short angles wrap before division, exactly as in interpolate_short_angles. */
static int draw_crowd_motion(RouteNpc *npc, int mode)
{
    Motion *motion = npc->motion;
    unsigned slot = npc->placement->model & 255U;
    unsigned bank = npc->motions == crowd_a_motions   ? 0U
                    : npc->motions == crowd_b_motions ? 1U
                    : npc->motions == crowd_c_motions ? 2U
                                                      : 3U;
    if (bank == 3U) {
        if (npc->motions != crowd_e_motions) {
            return 0;
        }
        slot -= CROWD_E_FIRST_MODEL;
    }
    if (!motion || motion->index != (CHANNEL_POSITION | CHANNEL_SHORT_ANGLES) ||
        npc->frame >= motion->frames) {
        return 0;
    }
    unsigned clip_index;
    const CrowdBody *body =
        crowd_model(bank, slot, motion, motion->frames, &clip_index);
    if (!body || body->model != npc->model ||
        (uintptr_t)motion->tracks + sizeof(MotionTrack) * body->joint_count !=
            (uintptr_t)motion ||
        _nj_max_stack_size_ - _nj_stack_size_ < body->depth) {
        return 0;
    }
    unsigned frame = npc->frame;
    unsigned half = npc->sample.half;
    unsigned before = npc->sample.frame;
    if (half && (before >= motion->frames ||
                 (before + 1 == motion->frames ? 0 : before + 1) != frame)) {
        return 0;
    }
    if (mode == MESH_EASY) {
        if (!begin_crowd_pose(body, npc->model)) {
            return 0;
        }
    } else if (!begin_crowd_cel(body)) {
        return 0;
    }
    if (cull_crowd_pose(body, clip_index, mode == MESH_EASY)) {
        return 1;
    }
    njPushMatrixEx();
    shz_mat4x4_t *parents = (shz_mat4x4_t *)_nj_current_matrix_ptr_;
    const MotionTrack *tracks = motion->tracks;
    unsigned step = motion->frames;
    const ShortAngles *rotation = tracks->rotations;
    const CrowdJoint *joint = body->joints;
    for (unsigned i = 0; i < body->joint_count; ++i, ++joint) {
        if (i < 10 && body->joint_count == 11) {
            SHZ_PREFETCH(rotation + step + frame);
        }
        unsigned op = joint->flags;
        if (op & CROWD_PARENT) {
            shz_mat4x4_t *parent = parents + ((op & CROWD_PARENT) - 1);
            if (op & CROWD_RESTORE) {
                shz_xmtrx_load_4x4(parent);
            } else {
                shz_xmtrx_store_aligned32_4x4(parent);
            }
        }
        /* Vertex terminator, mesh and owning node are adjacent. */
        Mesh *mesh =
            (Mesh *)((uintptr_t)joint->source + (3 + 6 * joint->count) * 4U);
        Model *node = (Model *)(mesh + 1);
        if (i == 0 || body->joint_count == 3) {
            Vec3 *positions = tracks[i].positions;
            rotation = tracks[i].rotations;
            if (half) {
                Vec3 value;
                interpolate_vector(&value, &positions[before],
                                   &positions[frame], 0.5F);
                njTranslateEx(&value);
            } else {
                njTranslateEx(&positions[frame]);
            }
        } else if (op & CROWD_TRANSLATE) {
            njTranslateEx(&node->position);
        }
        const ShortAngles *key = rotation + frame;
        if (half) {
            const ShortAngles *prev = rotation + before;
            njRotateXYZ(0, half_turn(prev->x, key->x),
                        half_turn(prev->y, key->y), half_turn(prev->z, key->z));
        } else {
            njRotateXYZ(0, key->x, key->y, key->z);
        }
        rotation += step;
        if (op & CROWD_SCALE) {
            njScaleEx(&node->scale);
        }
        if (mode == MESH_EASY) {
            project_crowd_joint(joint);
        } else {
            draw_crowd_cel_joint(joint);
        }
    }
    njPopMatrixEx();
    if (mode == MESH_EASY) {
        return end_crowd_pose();
    }
    end_crowd_cel();
    return 1;
}
#endif

static void draw_npc_pose(RouteNpc *npc, int mode)
{
#ifdef __sh__
    if (draw_crowd_motion(npc, mode)) {
        return;
    }
#endif
    walk_npc_pose(npc, mode);
}
#define DRAW_NPC_POSE(task, mode) draw_npc_pose(NPC(task), mode)
#define VIEW_YAW(task)                                                         \
    (NPC(task)->sample.half ? NPC(task)->sample.yaw : NPC(task)->yaw)
#else
#define DRAW_NPC_POSE(task, mode)                                              \
    draw_motion_frame(NPC(task)->model, NPC(task)->motion, NPC(task)->frame,   \
                      mode)
#define VIEW_YAW(task) NPC(task)->yaw
#endif

void draw_npc(Task *task)
{
#ifdef NONMATCHING
    float depth;
    int view = draw_view(task, &depth);
    if (!view) {
        return;
    }
#if defined(DREAMCAST) && defined(__sh__) && SHINE_SCENERY
    if (scene_wall_hides_sphere(npc_visibility_offset.center.x,
                                npc_visibility_offset.center.y,
                                npc_visibility_offset.center.z, 10.5F)) {
        return;
    }
#endif
#else
    int view = npc_visibility(task);
    if (!view) {
        NPC(task)->flags |= NPC_CULLED;
        return;
    }
    NPC(task)->flags &= ~NPC_CULLED;
    if (NPC(task)->flags & NPC_HIDDEN) {
        return;
    }
#endif
    njSetTexture(NPC(task)->texture);
    if (view == NPC_VIEW_FULL) {
        NinjaMaterial shadow = npc_route_shadow;
        njControl3D(NJD_CONTROL_3D_NO_CLIP_CHECK | NJD_CONTROL_3D_SHADOW);
        DRAW_NPC_POSE(task, MESH_TOON);
        njPushMatrixEx();
        rotate_y(enemy_shadow_angle - VIEW_YAW(task));
        shadow.alpha = -0.5F;
        njControl3D(NJD_CONTROL_3D_NO_CLIP_CHECK |
                    NJD_CONTROL_3D_OFFSET_MATERIAL | NJD_CONTROL_3D_SHADOW |
                    NJD_CONTROL_3D_CNK_CONSTANT_ATTR);
        set_constant_material(&shadow);
        njSetTexture(enemy_shared_extra_texture);
        njCnkEasyDrawObject(enemy_shared_extra_model);
        njPopMatrixEx();
    } else {
        NinjaMaterial color = npc_route_fade;
        njControl3D(NJD_CONTROL_3D_NO_CLIP_CHECK |
                    NJD_CONTROL_3D_OFFSET_MATERIAL | NJD_CONTROL_3D_SHADOW |
                    NJD_CONTROL_3D_CNK_CONSTANT_ATTR);
        njSetConstantAttr(-1, NJD_FST_UA);
        if (view == NPC_VIEW_CLOSE) {
            color.alpha = 1 - VIEW_DEPTH(task) * npc_inv_fade;
            color.alpha = -game_sqrt(color.alpha);
            set_constant_material(&color);
            DRAW_NPC_POSE(task, MESH_TOON);
        } else {
            color.alpha = (VIEW_DEPTH(task) - npc_near) * npc_inv_range;
            color.alpha = -game_sqrt(color.alpha);
            set_constant_material(&color);
            DRAW_NPC_POSE(task, MESH_EASY);
        }
    }
}

void update_alt_npc(Task *task)
{
    RouteNpc *npc = NPC(task);
    if (npc->sound) {
        if (npc->sound->finished) {
            delete_task(&npc->sound->task);
            npc->sound = 0;
        } else {
            position_effect(npc->sound, &npc->position);
        }
    }
    npc->distance = njDistanceP2P(&npc->position, &npc->player->position);
    if (!(npc->flags & (NPC_CULLED | NPC_HIDDEN))) {
        if (npc->state > NPC_WAIT_SPAWN && npc->state != NPC_REACT &&
            (try_npc_player_dodge(task) || try_npc_group_dodge(task))) {
            npc->state = NPC_START_REACTION;
        }
    }
    npc_alt_route_states[npc->state](task);
    if ((npc->placement->model & 0xff) == NPC_ALT_MODEL_B &&
        npc->state == NPC_IDLE_LOOP && !npc->sound &&
        npc->timer++ > 20 * GAME_TICKS_PER_SECOND && npc->depth > 0 &&
        npc->depth < 100.0F) {
        npc->sound = play_npc_sound(task, &npc->position, -4);
        npc->timer = 0;
    }
#ifdef NONMATCHING
    place_npc(task);
#else
    njPushMatrixEx();
    njTranslateEx(&npc->position);
    rotate_y(npc->yaw);
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
    njPopMatrixEx();
#endif
}

void draw_alt_npc(Task *task)
{
#ifdef NONMATCHING
    float depth;
    int view = draw_view(task, &depth);
    if (!view) {
        return;
    }
#if defined(DREAMCAST) && defined(__sh__) && SHINE_SCENERY
    if (scene_wall_hides_sphere(npc_visibility_offset.center.x,
                                npc_visibility_offset.center.y,
                                npc_visibility_offset.center.z, 10.5F)) {
        return;
    }
#endif
#else
    int view = npc_visibility(task);
    if (!view) {
        NPC(task)->flags |= NPC_CULLED;
        return;
    }
    NPC(task)->flags &= ~NPC_CULLED;
    if (NPC(task)->flags & NPC_HIDDEN) {
        return;
    }
#endif
    njSetTexture(NPC(task)->texture);
    if (view == NPC_VIEW_FULL) {
        njControl3D(NJD_CONTROL_3D_NO_CLIP_CHECK | NJD_CONTROL_3D_SHADOW);
        DRAW_NPC_POSE(task, MESH_TOON);
    } else {
        NinjaMaterial color = npc_alt_route_fade;
        njControl3D(NJD_CONTROL_3D_NO_CLIP_CHECK |
                    NJD_CONTROL_3D_OFFSET_MATERIAL | NJD_CONTROL_3D_SHADOW |
                    NJD_CONTROL_3D_CNK_CONSTANT_ATTR);
        njSetConstantAttr(-1, NJD_FST_UA);
        if (view == NPC_VIEW_CLOSE) {
            color.alpha = 1 - VIEW_DEPTH(task) * npc_inv_fade;
            color.alpha = -game_sqrt(color.alpha);
            set_constant_material(&color);
            DRAW_NPC_POSE(task, MESH_TOON);
        } else {
            color.alpha = (VIEW_DEPTH(task) - npc_near) * npc_inv_range;
            color.alpha = -game_sqrt(color.alpha);
            set_constant_material(&color);
            DRAW_NPC_POSE(task, MESH_EASY);
        }
    }
}

void init_npc_command(Task *task, Command *entry)
{
    RouteNpc *npc = (RouteNpc *)task;
    NpcCommand *cmd = (NpcCommand *)entry;
    cmd->model = npc->model;
    cmd->texture = npc->texture;
    cmd->motion = npc->motion;
    cmd->frame = npc->frame;
}

static inline void draw_queued_npc(NpcCommand *cmd)
{
    njControl3D(0);
    njSetTexture(cmd->texture);
    draw_motion_frame(cmd->model, cmd->motion, cmd->frame, MESH_TOON);
}

void draw_npc_command(Command *entry)
{
    draw_queued_npc((NpcCommand *)entry);
}
