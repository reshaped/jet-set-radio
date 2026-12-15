#include "enemy/enemy_banks.h"
#include "enemy/enemy_sound.h"
#include "enemy/enemy_resources.h"
#include "ninja_memory.h"
#include "enemy/squad/member_assets.h"

#pragma opt_propagation off
void setup_riot_police_squad(Task *task, EnemySpawn *spawn)
{
    setup_formation_with_draw(task, &riot_police_movement, &riot_police_timing,
                              riot_police_formations, init_riot_police_member,
                              sizeof(EnemyMember), draw_enemy_member);
}

#pragma opt_propagation on

void rebase_riot_police(unsigned old_base, unsigned base)
{
    unsigned i;
    relocate_model_ref(&riot_police_models[0], old_base, base);
    relocate_model_ref(&riot_police_vehicle, old_base, base);
    relocate_model_ref(&riot_police_model_alt, old_base, base);
    relocate_model_ref(&riot_police_vehicle_alt, old_base, base);
    for (i = 0; riot_police_motions[i]; ++i) {
        relocate_motion_ref(riot_police_models[0], &riot_police_motions[i],
                            old_base, base);
    }
    for (i = 0; i < 2; ++i) {
        relocate_model_ref(&riot_police_part_models[i], old_base, base);
        relocate_model_ref(&riot_police_model_pair_b[i], old_base, base);
        relocate_model_ref(&riot_police_model_pair_c[i], old_base, base);
        relocate_model_ref(&riot_police_model_pair_d[i], old_base, base);
        relocate_collision_ref(&riot_police_nodes[i], old_base, base);
    }
    relocate_motion_ref(riot_police_part_models[0],
                        &riot_police_part_motions[0], old_base, base);
    relocate_motion_ref(riot_police_model_pair_b[0],
                        &riot_police_part_motions[1], old_base, base);
    njMemCopy4(riot_police_vehicle_motions, riot_police_motions, 36);
    riot_police_vehicle_motions[11] = riot_police_vehicle_motions[9];
}

int select_riot_police_sound(int cue, int variant)
{
    float choice;

    switch (cue) {
    case ENEMY_CUE_WAKE:
        choice = rand() / RAND_RANGE;
        if (choice <= 0.33F) {
            return 0x10000;
        }
        if (choice <= 0.66F) {
            return 0x10001;
        }
        return 0x10002;
    case ENEMY_CUE_GROUP_ATTACK:
        if (variant == 1) {
            return 8;
        }
        if (variant <= 3) {
            return 9;
        }
        return 10;
    case ENEMY_CUE_DISPATCH:
        return 0x10004;
    case ENEMY_CUE_ATTACK:
        return 0x10005;
    case ENEMY_CUE_MOVE:
        if (variant == 1) {
            return ENEMY_SFX_MOVE_SOLO;
        }
        if (variant <= 3) {
            return ENEMY_SFX_MOVE_SMALL;
        }
        return ENEMY_SFX_MOVE_LARGE;
    case ENEMY_CUE_AIRBORNE:
        return 0x1000e;
    }
    return -1;
}

static inline Motion *create_member_motion(Model *model, Motion *motion)
{
    return allocate_motion(model, motion, 1);
}

#pragma opt_common_subs off
void init_riot_police_member(Task *task)
{
    EnemyMember *m = MEMBER(task);
    m->textures = riot_police_texture;
    m->model = riot_police_models[0];
    m->alternate_model = riot_police_model_alt;
    m->motions = riot_police_motions;
    m->actions = riot_police_actions;
    m->animations = riot_police_motion_steps;
    m->animation = m->previous_animation = MEMBER_ANIM_WAIT;
    m->started = 0;
    m->stride_frame = 0;
    m->blend_frame = m->overlay_frame = m->frame = 0;
    m->state = MEMBER_START;
    m->point.flags = ENEMY_WAIT_PATH | ENEMY_HIDDEN;
    m->sound = 0;
    m->shadow = enemy_shared_shadow;
    m->register_collision = 0;
    m->before_draw = 0;
    m->point.bounds = &enemy_bounds;
    m->grab_slot = -1;
    m->turn_offsets = enemy_turn_offsets;
    m->action_offsets = enemy_action_offsets;
    m->action_ranges = enemy_action_ranges;
    m->turn_angle = enemy_turn_angles[0];
    m->motion = create_member_motion(m->model, riot_police_motions[0]);
    m->secondary = create_member_motion(m->model, riot_police_motions[0]);
    m->segment = create_segment(task->id);
    m->probe[0] = create_segment(task->id);
    m->probe[1] = create_segment(task->id);
    m->probe[2] = create_segment(task->id);
    m->body = create_body(4, 5, 0, &enemy_capsule_model);
    m->alternate = create_body(4, 5, 0, &enemy_alt_capsule_model);
    m->extra = create_body(4, 1, 0, &enemy_sphere_model);
    m->collision = create_collision_group(&enemy_panel_model);
}
