#include "enemy/enemy_banks.h"
#include "enemy/enemy_sound.h"
#include "enemy/enemy_resources.h"
#include "motion/enemy_view.h"
#include "enemy/squad/member_setup.h"
#include "enemy/squad/pack.h"
#include "archives/relocate.h"
#include "motion/allocate.h"
#include "motion/shadow.h"

void init_pack_member(Task *);
void register_pack_collision(Task *);
void draw_pack_member(Task *);

#pragma opt_propagation off
void setup_pack_formation(Task *task, EnemySpawn *spawn)
{
    setup_formation_with_draw(task, &pack_movement, &pack_timing,
                              pack_formations, init_pack_member,
                              sizeof(PackMember), draw_pack_member);
}

#pragma opt_propagation reset
void rebase_pack_assets(unsigned old_base, unsigned base)
{
    int i = 0;
    relocate_model_ref(&dog_models[0], old_base, base);
    relocate_model_ref(&dog_model_alt, old_base, base);
    for (; dog_motions[i]; ++i) {
        relocate_motion_ref(dog_models[0], &dog_motions[i], old_base, base);
    }
    relocate_model_ref(&dog_shadow, old_base, base);
}

int select_pack_sound(int cue, int variant)
{
    switch (cue) {
    case ENEMY_CUE_WAKE:
        if (variant == 1) {
            return 0xffff0007;
        }
        if (variant <= 3) {
            return 0xffff0008;
        }
        return 0xffff0009;
    case ENEMY_CUE_GROUP_ATTACK:
    case ENEMY_CUE_AIM:
    case ENEMY_CUE_DISPATCH:
        break;
    case ENEMY_CUE_ATTACK:
        return 0xffff000b;
    case ENEMY_CUE_MOVE:
        break;
    }
    return -1;
}

#pragma opt_common_subs off
void init_pack_member(Task *task)
{
    EnemyMember *v = MEMBER(task);
    v->textures = dog_texture;
    v->model = dog_models[0];
    v->alternate_model = dog_model_alt;
    v->motions = dog_motions;
    v->actions = pack_actions;
    v->animations = pack_motions;
    v->animation = v->previous_animation = MEMBER_ANIM_WAIT;
    v->started = 0;
    v->stride_frame = 0;
    v->frame = 0;
    v->blend_frame = v->overlay_frame = 0;
    v->state = MEMBER_START;
    v->point.flags = ENEMY_WAIT_PATH | ENEMY_HIDDEN;
    v->shadow = dog_shadow;
    v->register_collision = register_pack_collision;
    v->before_draw = 0;
    v->grab_slot = -1;
    v->turn_offsets = pack_turn_offsets;
    v->action_offsets = pack_action_offsets;
    v->action_ranges = pack_action_ranges;
    v->turn_angle = pack_turn_angle;
    v->point.bounds = &pack_bounds;
    v->motion = allocate_motion(v->model, dog_motions[0], 1);
    v->secondary = allocate_motion(v->model, dog_motions[0], 1);
    v->segment = create_segment(task->id);
    v->probe[0] = v->probe[1] = v->probe[2] = 0;
    v->body = create_body(4, 5, 0, &pack_capsule_model);
    v->alternate = create_body(4, 5, 0, &pack_alt_capsule_model);
    v->extra = 0;
}

void register_pack_collision(Task *task)
{
    if (MEMBER(task)->animation == MEMBER_ANIM_WAIT) {
        njPushMatrixEx();
        njUnitMatrix(0);
        tilt_pack_member(task);
        njPopMatrixEx();
    }
    register_member_collision(task);
}

void draw_pack_member(Task *task)
{
    EnemyMovement *movement;
    int detail;
    if (MEMBER(task)->point.flags & (ENEMY_DEPARTED | ENEMY_HIDDEN)) {
        return;
    }
    movement = MEMBER(task)->group->movement;
    detail =
        set_enemy_fade(&pack_bounds, movement->near_range, movement->far_range);
    if (!detail) {
        MEMBER(task)->point.flags |= MEMBER_CULLED;
        return;
    }
    MEMBER(task)->point.flags &= ~MEMBER_CULLED;
    njSetTexture(MEMBER(task)->textures);
    if (detail == ENEMY_FULL_DETAIL) {
        draw_motion(MEMBER(task)->model, MEMBER(task)->motion, 0, MESH_TOON);
        set_mesh_rotation(0);
        draw_motion(MEMBER(task)->shadow, MEMBER(task)->motion, 0,
                    MESH_ROTATED);
    } else if (detail == ENEMY_LOW_DETAIL) {
        /* set_enemy_fade never returns ENEMY_LOW_DETAIL, so this arm never
         * runs */
        draw_motion(MEMBER(task)->alternate_model, MEMBER(task)->motion, 0,
                    MESH_TOON);
        set_mesh_rotation(0);
        draw_motion(MEMBER(task)->shadow, MEMBER(task)->motion, 0,
                    MESH_ROTATED);
    } else {
        draw_motion(MEMBER(task)->alternate_model, MEMBER(task)->motion, 0,
                    MESH_EASY);
    }
}
