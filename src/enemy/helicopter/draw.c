#include "player/player.h"
#include "enemy/enemy_tracking.h"
#include "draw/matrix.h"
#include "draw/ninja_state.h"
#include "motion/vector.h"
#include "ninja_memory.h"
#include "stages/group.h"
#include "draw/material.h"
#include "enemy/enemy_sound_slots.h"
#include "collision/body_model.h"
#include "enemy/helicopter/helicopter.h"
#include "stages/stage_targets.h"
#include "stages/draw.h"
#include "motion/allocate.h"
#include "motion/discrete.h"
#include "task/pool.h"
#include "task/queue.h"
#include "motion/mesh.h"

/* the landed helicopter's parts, as a HelicopterCommand keeps them */
typedef struct {
    int action;
    Model **models;
    Motion **motions;
    float frame[3], fade[6];
#ifdef NONMATCHING
    TextureList *textures;
#endif
} HelicopterParts;

/* a snapshot of the helicopter for the paused frames' scene history. on
 * SH-4 it fills a 124-byte pool block exactly. with HELICOPTER_DRAW_PARTS
 * set, model is the alternate model and data.motion its clip. parts is then
 * a pool block of its own. otherwise parts is 0, and data.pose is a heap
 * copy of the baked pose. destroy_helicopter_command frees either */
typedef struct {
    Command command;
    TextureList *textures;
    Model *model;
    union {
        Motion *motion;
        PoseHeader *pose;
    } data;
    short frame, detail_frame;
    Vec3 origin;
    int x, y;
    HelicopterParts *parts;
    unsigned type;
    BoundingSphere *bounds;
} HelicopterCommand;

void draw_helicopter_pair(Model **models, Motion **motions, float *frame,
                          float *fade);
void draw_helicopter_groups(Model **models, Motion **motions, float *frame,
                            float *fade, float time);

void init_helicopter_command(Task *task, Command *entry);
void destroy_helicopter_command(Command *entry);
void draw_helicopter_command(Command *entry);

#define ACTION(v) ((v)->action & 0xffU)
#define TARGET(v) ((v)->enemy->group_target)

/* update_helicopter queues a HelicopterCommand while the skater lies within
 * this distance */
#define HELICOPTER_COMMAND_RANGE 500
/* draw_helicopter_command draws nothing while bounds' center lies past this
 * camera depth */
#define HELICOPTER_COMMAND_DEPTH 500

#pragma opt_common_subs off

#define ACTOR(t) ((Helicopter *)(t))

void update_helicopter(Task *task)
{
    if (ACTOR(task)->enemy->flags & ENEMY_DEPARTED) {
        return;
    }
    if (ACTOR(task)->sound) {
        if (ACTOR(task)->sound->finished) {
            delete_task(&ACTOR(task)->sound->task);
            ACTOR(task)->sound = 0;
        } else {
            position_effect(ACTOR(task)->sound, &ACTOR(task)->enemy->position);
        }
    }
    if (ACTOR(task)->extra_sound) {
        if (ACTOR(task)->extra_sound->finished) {
            delete_task(&ACTOR(task)->extra_sound->task);
            ACTOR(task)->extra_sound = 0;
        } else {
            position_effect(ACTOR(task)->extra_sound,
                            &ACTOR(task)->enemy->position);
        }
    }
    ACTOR(task)->enemy->distance = njDistanceP2P(
        &ACTOR(task)->enemy->position, &ACTOR(task)->enemy->player->position);
    helicopter_actions[ACTION(ACTOR(task))](ACTOR(task));
    update_helicopter_motion(ACTOR(task));
    if (ACTOR(task)->enemy->flags & ENEMY_HIDDEN) {
        return;
    }
    if (ACTION(ACTOR(task)) >= HELICOPTER_SELECT_STOP &&
        ACTION(ACTOR(task)) <= HELICOPTER_PREPARE_LANDING) {
        offer_enemy_sound(&ACTOR(task)->enemy->position, ENEMY_SOUND_24_FLIGHT);
        if (TARGET(ACTOR(task)) && TARGET(ACTOR(task))->completed) {
            ACTOR(task)->enemy->flags |= ENEMY_TARGET_COMPLETE;
        }
    }
    njPushMatrixEx();
    njTranslateEx(&ACTOR(task)->enemy->position);
    rotate_y(ACTOR(task)->enemy->rotation.y);
    rotate_x(-ACTOR(task)->enemy->rotation.x);
    rotate_z(-ACTOR(task)->enemy->rotation.z);
    ACTOR(task)->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(ACTOR(task)->task.matrix));
    if (!(ACTOR(task)->enemy->flags & HELICOPTER_DRAW_PARTS)) {
        if (ACTION(ACTOR(task)) == HELICOPTER_DESCEND) {
            register_body_motion(ACTOR(task)->body, 0, 0, 0,
                                 ACTOR(task)->task.id, 0);
            refresh_body_position(ACTOR(task)->model_body);
        } else {
            if (ACTOR(task)->enemy->flags & HELICOPTER_DETAIL_ACTIVE) {
                aim_helicopter_detail(ACTOR(task));
                helicopter_detail_actions[ACTOR(task)->detail_action & 0xffU](
                    ACTOR(task));
            } else if (can_start_helicopter_detail(ACTOR(task))) {
                ACTOR(task)->enemy->flags |= HELICOPTER_DETAIL_ACTIVE;
                ACTOR(task)->detail_action = HELICOPTER_DETAIL_START;
            }
            register_body_motion(ACTOR(task)->model_body, ACTOR(task)->baked, 0,
                                 0, ACTOR(task)->task.id, 0);
            refresh_body_position(ACTOR(task)->body);
        }
        if (TARGET(ACTOR(task)) && !TARGET(ACTOR(task))->completed) {
            transform_target(TARGET(ACTOR(task)));
            update_target_instance(TARGET(ACTOR(task)), 0);
        }
        add_enemy_point(&ACTOR(task)->enemy->position,
                        ACTOR(task)->enemy->type);
    } else {
        register_body_motion(ACTOR(task)->body, 0, 0, 0, ACTOR(task)->task.id,
                             0);
        register_body_motion(ACTOR(task)->model_body, 0, 0, 0,
                             ACTOR(task)->task.id, 0);
        register_collision_motion(ACTOR(task)->group, 0, 0, 0,
                                  ACTOR(task)->task.id, 0);
    }
    njPopMatrixEx();
    if (ACTOR(task)->cooldown > 0) {
        --ACTOR(task)->cooldown;
    }
    if (ACTOR(task)->enemy->distance < HELICOPTER_COMMAND_RANGE) {
        create_command(&ACTOR(task)->task, draw_helicopter_command,
                       init_helicopter_command, destroy_helicopter_command,
                       sizeof(HelicopterCommand));
    }
}

#pragma opt_common_subs on

void draw_helicopter(Task *task)
{
    int detail;
    void (*draw)(Helicopter *, int);

    if (ACTOR(task)->enemy->flags & (ENEMY_HIDDEN | ENEMY_DEPARTED)) {
        return;
    }
    detail =
        helicopter_fade(ACTOR(task)->bounds,
                        ACTOR(task)->movement->near_range * enemy_view_scale,
                        ACTOR(task)->movement->far_range * enemy_view_scale);
    if (!detail) {
        ACTOR(task)->enemy->flags |= HELICOPTER_CULLED;
        if (!(ACTOR(task)->enemy->flags & HELICOPTER_DRAW_PARTS)) {
            njControl3D(NJD_CONTROL_3D_TRANS_MODIFIER);
            draw_motion(ACTOR(task)->shadow, ACTOR(task)->baked, 0,
                        MESH_SHADOW);
        }
        return;
    }
    draw = ACTOR(task)->draw;
    ACTOR(task)->enemy->flags &= ~HELICOPTER_CULLED;
    draw(ACTOR(task), detail);
}

#pragma opt_common_subs off

static inline void capture_helicopter_pose(Helicopter *v,
                                           HelicopterCommand *cmd)
{
    if (v->enemy->flags & HELICOPTER_DRAW_PARTS) {
        cmd->model = v->alternate;
        cmd->textures = v->alternate_textures;
        cmd->data.motion = v->motion;
        cmd->frame = v->frame;
        cmd->parts = allocate_block(sizeof(HelicopterParts));
#ifdef NONMATCHING
        if (!cmd->parts) {
            cancel_command(&cmd->command);
            return;
        }
#endif
        cmd->parts->action = v->action & 0xffU;
        cmd->parts->models = v->part_models;
#ifdef NONMATCHING
        cmd->parts->textures = v->part_textures;
#endif
        cmd->parts->motions = v->part_motions;
        njMemCopy(cmd->parts->frame, v->part_frame, sizeof(v->part_frame));
        njMemCopy(cmd->parts->fade, v->part_fade, sizeof(v->part_fade));
    } else {
        cmd->model = v->model;
        cmd->textures = v->textures;
        cmd->data.pose = copy_motion_pose(v->model, v->baked);
#ifdef NONMATCHING
        if (!cmd->data.pose) {
            cancel_command(&cmd->command);
            return;
        }
#endif
        cmd->frame = 0;
        cmd->parts = 0;
        if (v->detail) {
            cmd->detail_frame = v->detail_frame;
            cmd->origin = v->origin;
            cmd->x = v->aim.x;
            cmd->y = v->aim.y;
        } else {
            cmd->detail_frame = -1;
        }
    }
    cmd->type = v->enemy->type;
    cmd->bounds = v->bounds;
    retain_enemy_bank(cmd->type);
}

void init_helicopter_command(Task *task, Command *entry)
{
    capture_helicopter_pose((Helicopter *)task, (HelicopterCommand *)entry);
}

static inline void release_helicopter_pose(HelicopterCommand *cmd)
{
    if (cmd->parts) {
        free_block(cmd->parts);
    } else {
        syFree(cmd->data.pose);
    }
    release_enemy_bank(cmd->type);
}

void destroy_helicopter_command(Command *entry)
{
    release_helicopter_pose((HelicopterCommand *)entry);
}

void draw_helicopter_command(Command *entry)
{
    HelicopterCommand *cmd = (HelicopterCommand *)entry;
    float depth;

    if (!sphere_depth_visible(&cmd->bounds->center, cmd->bounds->radius,
                              HELICOPTER_COMMAND_DEPTH, &depth)) {
        return;
    }
    njSetTexture(cmd->textures);
    if (cmd->parts) {
        Motion *motion = cmd->data.motion;
        draw_motion_frame(cmd->model, motion, cmd->frame, MESH_TOON);
#ifdef NONMATCHING
        /* @bug the original draws the parts with the alternate model's
         * textures. the port sets part_textures here, as
         * draw_helicopter_parts does */
        njSetTexture(cmd->parts->textures);
#endif
        if (cmd->parts->action == HELICOPTER_LAND) {
            draw_helicopter_pair(cmd->parts->models, cmd->parts->motions,
                                 cmd->parts->frame, cmd->parts->fade);
        } else if (cmd->parts->action == HELICOPTER_START_PULSES) {
            draw_helicopter_groups(cmd->parts->models, cmd->parts->motions,
                                   cmd->parts->frame, cmd->parts->fade,
                                   cmd->frame);
        }
    } else {
        draw_pose(cmd->model, cmd->data.pose, MESH_TOON);
        if (cmd->detail_frame >= 0) {
            njPopMatrixEx();
            njPushMatrixEx();
            njTranslateEx(&cmd->origin);
            rotate_y(cmd->y);
            rotate_x(-cmd->x);
            njControl3D(0);
            njSetTexture(enemy_shared_texture);
            draw_motion_frame(enemy_shared_model_d, enemy_shared_motion_d,
                              cmd->detail_frame, MESH_EASY);
            njPopMatrixEx();
            njPushMatrixEx();
        }
    }
}

void init_helicopter_common(Helicopter *v)
{
    v->action = v->unused_action = HELICOPTER_START;
    v->sound = v->extra_sound = 0;
    v->detail_model = enemy_shared_model_d;
    v->draw = draw_helicopter_model;
    v->baked = allocate_motion(v->model, v->motions[HELICOPTER_CLIP_FLIGHT], 1);
    v->segment = create_segment(v->task.id);
    v->body = create_body(64, 1, 0, &helicopter_body_model);
}

void draw_helicopter_model(Helicopter *v, int detail)
{
    int mode;
    Model *model;

    if (detail == HELICOPTER_NEAR) {
        model = v->model;
        mode = MESH_TOON;
    } else {
        model = v->secondary;
        mode = MESH_EASY;
    }
    njSetTexture(v->textures);
    draw_motion_frame(model, v->baked, 0, mode);
    njControl3D(NJD_CONTROL_3D_TRANS_MODIFIER);
    draw_motion(v->shadow, v->baked, 0, MESH_SHADOW);
    if (draw_target_effect(v->enemy->group_target, &v->enemy->target_frame)) {
        njSetTexture(v->enemy->target_textures);
        draw_motion((v->enemy->group_target)->model, v->baked, 0, MESH_SIMPLE);
    }
    if (v->detail) {
        njPopMatrixEx();
        njPushMatrixEx();
        njTranslateEx(&v->origin);
        rotate_y(v->aim.y);
        rotate_x(-v->aim.x);
        njControl3D(0);
        njSetTexture(enemy_shared_texture);
        draw_motion(v->detail_model, v->detail, v->detail_frame, MESH_EASY);
        njPopMatrixEx();
        njPushMatrixEx();
    }
}

void draw_helicopter_parts(Helicopter *v, int detail)
{
    njSetTexture(v->alternate_textures);
    if (detail == HELICOPTER_NEAR) {
        draw_motion(v->alternate, v->motion, v->frame, MESH_TOON);
    } else {
        draw_motion(v->alternate_low, v->motion, v->frame, MESH_EASY);
    }
    njSetTexture(v->part_textures);
    if ((v->action & 0xffU) == HELICOPTER_LAND) {
        draw_helicopter_pair(v->part_models, v->part_motions, v->part_frame,
                             v->part_fade);
    } else if ((v->action & 0xffU) == HELICOPTER_START_PULSES) {
        draw_helicopter_groups(v->part_models, v->part_motions, v->part_frame,
                               v->part_fade, v->frame);
    }
}

/* @bug draw_helicopter_pair and draw_helicopter_groups set only material's
 * alpha, so njSetConstantMaterial reads its red, green and blue as the stack
 * holds them. the port zeroes material */
#define PART_FADE(value)                                                       \
    if ((value) != 0) {                                                        \
        njControl3D(NJD_CONTROL_3D_OFFSET_MATERIAL | NJD_CONTROL_3D_SHADOW |   \
                    NJD_CONTROL_3D_CNK_CONSTANT_ATTR);                         \
        njSetConstantAttr(-1, NJD_FST_UA);                                     \
        material.alpha = (value);                                              \
        set_constant_material(&material);                                      \
    } else {                                                                   \
        njControl3D(NJD_CONTROL_3D_SHADOW);                                    \
    }

void draw_helicopter_pair(Model **models, Motion **motions, float *frame,
                          float *fade)
{
#ifdef NONMATCHING
    NinjaMaterial material = {0};
#else
    NinjaMaterial material;
#endif

    PART_FADE(fade[0])
    if (frame[0] < motions[0]->frames) {
        draw_motion(models[0], motions[0], frame[0], MESH_TOON);
    }
    if (frame[0] < motions[1]->frames) {
        draw_motion(models[1], motions[1], frame[0], MESH_EASY);
    }
}

void draw_helicopter_groups(Model **models, Motion **motions, float *frame,
                            float *fade, float time)
{
#ifdef NONMATCHING
    NinjaMaterial material = {0};
#else
    NinjaMaterial material;
#endif

    if (motions[2]->frames > frame[0]) {
        PART_FADE(fade[0])
        draw_motion(models[2], motions[2], frame[0], MESH_TOON);
        PART_FADE(fade[1])
        if (frame[0] < motions[3]->frames) {
            draw_motion(models[3], motions[3], frame[0], MESH_EASY);
        }
    }
    if (time >= HELICOPTER_PARTS_2_FRAME && motions[4]->frames > frame[1]) {
        PART_FADE(fade[2])
        draw_motion(models[4], motions[4], frame[1], MESH_TOON);
        PART_FADE(fade[3])
        if (frame[1] < motions[5]->frames) {
            draw_motion(models[5], motions[5], frame[1], MESH_EASY);
        }
    }
    if (time >= HELICOPTER_PARTS_3_FRAME && motions[6]->frames > frame[2]) {
        PART_FADE(fade[4])
        draw_motion(models[6], motions[6], frame[2], MESH_TOON);
        PART_FADE(fade[5])
        if (frame[2] < motions[7]->frames) {
            draw_motion(models[7], motions[7], frame[2], MESH_EASY);
        }
    }
}
