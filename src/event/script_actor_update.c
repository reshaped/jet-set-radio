#include "timing.h"
#include "motion/shadow.h"
#include "draw/chunk_light.h"
#include "draw/ninja_state.h"
#include "motion/math.h"
#include "event/script_actor.h"
#include "camera/camera.h"
#include "draw/matrix.h"
#include "player/player_assets.h"
#include "player/skater.h"
#include "enemy/enemy_group.h"
#include "task/draw.h"

static inline void loop_actor_motion(ScriptActor *actor)
{
    actor->frame += MOTION_STEP;
    if (actor->frame > actor->motion->frames + -1.0F) {
        actor->frame = 0.0F;
    }
}

#pragma opt_common_subs off
#pragma opt_propagation off
void update_script_actor(ScriptActor *actor)
{
    njPushMatrix(0);
    if (actor->path) {
        float last;
        sample_script_position(actor->path, &actor->position,
                               actor->path_frame);
        sample_script_rotation(actor->path, &actor->rotation,
                               actor->path_frame);
        sample_script_scale(actor->path, &actor->scale, actor->path_frame);
        actor->path_frame += MOTION_STEP;
        last = actor->path->frames + -1.0F;
        if (actor->path_frame > last) {
            actor->path_frame = last;
            actor->path = 0;
        }
    }
    if (actor->sound) {
        --actor->sound_ticks;
        if (actor->sound_ticks < 0) {
            delete_task(&actor->sound->task);
            actor->sound = 0;
        } else {
            position_effect(actor->sound, &actor->position);
        }
    }
#ifdef NONMATCHING
    if (actor->skater >= 0 && actor->extra_motion) {
#else
    if (actor->skater >= 0) {
#endif
        actor->extra_frame += MOTION_STEP;
        if (actor->extra_frame > actor->extra_motion->frames + -1.0F) {
            actor->accessory = ACCESSORY_LOOP;
            set_actor_accessory(actor, actor->accessory);
            actor->extra_frame = 0.0F;
        }
    }
    switch (actor->state) {
    case ACTOR_NEW:
        actor->state = ACTOR_STILL;
        break;
    case ACTOR_STILL:
        break;
    case ACTOR_ONCE:
        actor->frame += MOTION_STEP;
        if (actor->frame > actor->motion->frames + -1.0F) {
            actor->frame = 0.0F;
            actor->state = ACTOR_STILL;
        }
        break;
    case ACTOR_HOLD: {
        float last;
        actor->frame += MOTION_STEP;
        last = actor->motion->frames + -1.0F;
        if (actor->frame > last) {
            actor->frame = last;
            actor->state = ACTOR_STILL;
        }
        break;
    }
    case ACTOR_LOOP:
        loop_actor_motion(actor);
        break;
    case ACTOR_SEEK:
        loop_actor_motion(actor);
        break;
    }

    if (actor->skater >= 0 && actor->motion) {
        JointMatrix joints[2];
        joints[0].joint = ACCESSORY_JOINT;
        joints[0].matrix = actor->accessory_matrix;
        joints[1].joint = -1;
        joints[1].matrix = 0;
        motion_matrices(actor->model, actor->motion, actor->frame, joints);
    }
    njTranslateEx(&actor->position);
    njRotateEx(&actor->rotation, 0);
    njScaleEx(&actor->scale);
    actor->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(actor->task.matrix));
    njPopMatrix(1);
}

void draw_script_actor(ScriptActor *actor)
{
    apply_camera_lighting();
    njControl3D(0);
    njPushMatrix(0);
    if (actor->texture) {
        njSetTexture(actor->texture);
    }
    if (actor->motion) {
        if (actor->model) {
            draw_motion(actor->model, actor->motion, actor->frame, MESH_TOON);
            if (actor_shadow_faces_light(actor->type)) {
                Vec3 direction;
                get_light_direction(&direction);
                set_mesh_rotation(-(actor->rotation.y +
                                    game_angle(direction.x, direction.z)));
            } else {
                set_mesh_rotation(0);
            }
            draw_motion(actor->shadow, actor->motion, actor->frame,
                        actor->shadow_mode);
#ifdef NONMATCHING
            if (actor->skater >= 0 && actor->extra_model &&
                actor->extra_motion && actor->extra_texture) {
#else
            if (actor->skater >= 0) {
#endif
                njControl3D(0);
                njMultiMatrix(0, MATRIX_ARG(actor->accessory_matrix));
                njSetTexture(actor->extra_texture);
                draw_motion(actor->extra_model, actor->extra_motion,
                            actor->extra_frame, MESH_TOON);
            }
        }
    } else if (actor->model) {
        draw_toon_object(actor->model);
        njCnkModDrawObject(actor->shadow);
    }
    njPopMatrix(1);
}

int actor_player_id(int type)
{
    switch (type) {
    case ENEMY_LOVE_SHOCKERS:
        return SKATER_LOVE_SHOCKERS;
    case ENEMY_POISON_JAM:
        return SKATER_POISON_JAM;
    case ENEMY_NOISE_TANKS:
        return SKATER_NOISE_TANKS;
    default:
#ifdef NONMATCHING
        return -1;
#else
        for (;;) {
        }
#endif
    }
}

int is_rival_type(int type)
{
    switch (type) {
    case ENEMY_LOVE_SHOCKERS:
    case ENEMY_POISON_JAM:
    case ENEMY_NOISE_TANKS:
        return 1;
    }
    return 0;
}

void set_actor_accessory(ScriptActor *actor, int index)
{
    actor->extra_texture =
        player_texture_5_variant(actor->skater, actor->variant);
    actor->extra_model = player_model_5_variant(actor->skater, actor->variant);
    actor->extra_motion = player_extra_motions(actor->skater)[index];
#ifdef NONMATCHING
    if (actor->extra_motion == UNUSED_MOTION) {
        actor->extra_motion = 0;
    }
#endif
}

int actor_extrudes_shadow(int type)
{
    int extrudes = 0;
    switch (type) {
    case ENEMY_TANK:
    case ENEMY_HELICOPTER:
        extrudes = 1;
        break;
    }
    return extrudes;
}

int actor_shadow_faces_light(int type)
{
    switch (type) {
    case ENEMY_DOG:
    case ENEMY_TANK:
    case ENEMY_PATROL_CAR:
    case ENEMY_POLICE_BIKE:
    case ENEMY_HELICOPTER:
    case ENEMY_SEDAN:
    case ENEMY_HEAVY_HELICOPTER:
        return 0;
    }
    return 1;
}
