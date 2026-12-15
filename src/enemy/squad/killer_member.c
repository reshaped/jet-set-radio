#include "enemy/enemy_banks.h"
#include "enemy/enemy_sound.h"
#include "enemy/squad/member_assets.h"

#pragma opt_propagation off
void setup_killer_squad(Task *task, EnemySpawn *spawn)
{
    setup_formation_with_draw(task, &killer_movement, &killer_timing,
                              killer_formations, init_killer_member,
                              sizeof(EnemyMember), draw_enemy_member);
}

#pragma opt_propagation on
void rebase_killer(unsigned old_base, unsigned base)
{
    int i = 0;

    relocate_model_ref(&killer_models[0], old_base, base);
    relocate_model_ref(&killer_model_alt, old_base, base);
    relocate_model_ref(&killer_vehicle, old_base, base);
    relocate_model_ref(&killer_vehicle_alt, old_base, base);
    for (; killer_motions[i]; ++i) {
        relocate_motion_ref(killer_models[0], &killer_motions[i], old_base,
                            base);
    }
}

int select_killer_sound(int cue, int variant)
{
    switch (cue) {
    case ENEMY_CUE_WAKE:
        if (rand() / RAND_RANGE < 0.5F) {
            return 0x30000;
        }
        return 0x30001;
    case ENEMY_CUE_GROUP_ATTACK:
        if (variant == 1) {
            return 0x30005;
        }
        if (variant <= 3) {
            return 0x30006;
        }
        return 0x30007;
    case ENEMY_CUE_DISPATCH:
        return 0x30002;
    case ENEMY_CUE_ATTACK:
        return 0x30003;
    case ENEMY_CUE_MOVE:
        if (variant == 1) {
            return ENEMY_SFX_MOVE_SOLO;
        }
        if (variant <= 3) {
            return ENEMY_SFX_MOVE_SMALL;
        }
        return ENEMY_SFX_MOVE_LARGE;
    case ENEMY_CUE_AIRBORNE:
        return 0x30009;
    }
    return -1;
}

#pragma opt_common_subs off
void init_killer_member(Task *task)
{
    EnemyMember *m = MEMBER(task);
    m->textures = killer_texture;
    m->model = killer_models[0];
    m->alternate_model = killer_model_alt;
    m->motions = killer_motions;
    m->actions = killer_actions;
    m->animations = killer_motion_steps;
    m->animation = m->previous_animation = MEMBER_ANIM_WAIT;
    m->started = 0;
    m->stride_frame = 0;
    m->blend_frame = m->overlay_frame = m->frame = 0;
    m->state = MEMBER_START;
    m->point.flags = ENEMY_WAIT_PATH | ENEMY_HIDDEN;
    m->shadow = enemy_shared_shadow;
    m->register_collision = 0;
    m->before_draw = 0;
    m->grab_slot = -1;
    m->turn_offsets = enemy_turn_offsets;
    m->action_offsets = enemy_action_offsets;
    m->action_ranges = enemy_action_ranges;
    m->turn_angle = enemy_turn_angles[0];
    m->point.bounds = &enemy_bounds;
    m->motion = allocate_motion(m->model, killer_motions[0], 1);
    m->secondary = allocate_motion(m->model, killer_motions[0], 1);
    m->segment = create_segment(task->id);
    m->probe[0] = create_segment(task->id);
    m->probe[1] = create_segment(task->id);
    m->probe[2] = create_segment(task->id);
    m->body = create_body(4, 5, 0, &enemy_capsule_model);
    m->alternate = create_body(4, 5, 0, &enemy_alt_capsule_model);
    m->extra = create_body(4, 1, 0, &enemy_sphere_model);
    m->collision = create_collision_group(&enemy_panel_model);
}
