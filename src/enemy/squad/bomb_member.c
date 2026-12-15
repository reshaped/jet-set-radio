#include "enemy/enemy_banks.h"
#include "motion/angles.h"
#include "enemy/enemy_sound.h"
#include "enemy/enemy_resources.h"
#include "enemy/squad/bomb_member.h"
#include "enemy/squad/member_assets.h"

#pragma opt_propagation off
void setup_bomb_squad(Task *task, EnemySpawn *spawn)
{
    EnemyTask *enemy = (EnemyTask *)task;
    SquadTask *squad;
    unsigned i;
    ChainPoint *previous = 0;
    EnemyMember *member;
    EnemyAttack *attack;
    unsigned offset;

    squad = SQUAD(create_task(task, update_enemy_squad, 0, init_enemy_squad,
                              destroy_enemy_squad, sizeof(SquadTask),
                              allocate_effect_id(), 0));
    attack = (EnemyAttack *)create_task(
        task, update_squad_attack, 0, init_squad_attack, destroy_squad_attack,
        sizeof(EnemyAttack), allocate_effect_id(), 0);
    squad->enemy = enemy;
    attack->enemy = enemy;
    if (spawn->type == ENEMY_BOMBER_ALT) {
        squad->movement = &bomb_fast_movement;
        attack->timing = &bomb_fast_timing;
    } else {
        squad->movement = &bomb_movement;
        attack->timing = &bomb_timing;
    }
    attack->timing->movement_interval = &squad->movement->interval;
    enemy->formation = bomb_formations[enemy->count - 1];
    enemy->chain = 0;
    njPushMatrixEx();
    njUnitMatrix(0);
    njTranslateEx(&enemy->position);
    rotate_y(enemy->rotation.y + ANGLE_HALF_TURN);
    /* offset is member i's byte offset into enemy->formation */
    i = 0;
    offset = i << 1;
    offset = (offset + i) << 2;
    while (i < (unsigned)enemy->count) {
        member = MEMBER(create_task_with_arg(
            task, update_bomb_member, draw_bomb_member, init_bomb_member,
            destroy_enemy_member, sizeof(BombMember), allocate_effect_id(),
            (void *)spawn->type, 0));
        member->group = squad;
        member->point.previous = 0;
        member->point.next = 0;
        member->point.task = &member->task;
        if (!i) {
            enemy->chain = &member->point;
        }
        if (previous) {
            previous->next = &member->point;
            member->point.previous = previous;
        }
        previous = &member->point;
        previous->index = i;
        transform_point((Vec3 *)((char *)enemy->formation + offset),
                        &previous->position);
        previous->goal.x = member->next_position.x = previous->position.x;
        previous->goal.y = member->next_position.y = previous->position.y;
        previous->goal.z = member->next_position.z = previous->position.z;
        njMemCopy(&previous->rotation, &enemy->rotation, sizeof(Angles));
        offset += sizeof(Vec3);
        ++i;
    }
    njPopMatrixEx();
}

#pragma opt_propagation on
void rebase_bomb(unsigned old_base, unsigned base)
{
    int i = 0;

    relocate_model_ref(&bomb_models[0], old_base, base);
    relocate_model_ref(&bomb_model_a_alt, old_base, base);
    relocate_model_ref(&bomb_model_b, old_base, base);
    relocate_model_ref(&bomb_model_b_alt, old_base, base);
    for (; bomb_motions[i]; ++i) {
        relocate_motion_ref(bomb_model_b, &bomb_motions[i], old_base, base);
    }
    relocate_model_ref(&bomb_extra_model, old_base, base);
    relocate_motion_ref(bomb_extra_model, &bomb_extra_motion, old_base, base);
}

int select_bomb_sound(int cue, int variant)
{
    switch (cue) {
    case ENEMY_CUE_WAKE:
        return 0x50000;
    case ENEMY_CUE_GROUP_ATTACK:
        if (variant == 1) {
            return 0x50006;
        }
        if (variant <= 3) {
            return 0x50007;
        }
        return 0x50008;
    case ENEMY_CUE_DISPATCH:
        return 0x50001;
    case ENEMY_CUE_ATTACK:
        return 0x50002;
    case ENEMY_CUE_MOVE:
        if (variant == 1) {
            return ENEMY_SFX_MOVE_SOLO;
        }
        if (variant <= 3) {
            return ENEMY_SFX_MOVE_SMALL;
        }
        return ENEMY_SFX_MOVE_LARGE;
    case ENEMY_CUE_AIRBORNE:
        return 0x50009;
    }
    return -1;
}

#pragma opt_common_subs off
void init_bomb_member(Task *task, void *arg)
{
    EnemyMember *m = MEMBER(task);

    m->textures = bomb_texture;
    if ((unsigned)arg == ENEMY_BOMBER) {
        m->model = bomb_model_b;
        m->alternate_model = bomb_model_b_alt;
    } else {
        m->model = bomb_models[0];
        m->alternate_model = bomb_model_a_alt;
    }
    m->motions = bomb_motions;
    m->actions = bomb_actions;
    m->animations = bomb_motion_steps;
    m->animation = m->previous_animation = MEMBER_ANIM_WAIT;
    m->started = 0;
    m->stride_frame = 0;
    m->blend_frame = m->overlay_frame = m->frame = 0;
    m->state = MEMBER_START;
    m->point.flags = ENEMY_WAIT_PATH | ENEMY_HIDDEN;
    m->shadow = enemy_shared_shadow;
    m->grab_slot = -1;
    m->turn_offsets = enemy_turn_offsets;
    m->action_offsets = enemy_action_offsets;
    m->action_ranges = enemy_action_ranges;
    m->turn_angle = enemy_turn_angles[0];
    m->point.bounds = &enemy_bounds;
    m->motion = allocate_motion(m->model, bomb_motions[0], 1);
    m->secondary = allocate_motion(m->model, bomb_motions[0], 1);
    m->segment = create_segment(task->id);
    m->probe[0] = create_segment(task->id);
    m->probe[1] = create_segment(task->id);
    m->probe[2] = create_segment(task->id);
    m->body = create_body(4, 5, 0, &enemy_capsule_model);
    m->alternate = create_body(4, 5, 0, &enemy_alt_capsule_model);
    m->extra = create_body(4, 1, 0, &enemy_sphere_model);
    m->collision = create_collision_group(&enemy_panel_model);
    BOMB_MEMBER(task)->pulses[0] = 0;
    BOMB_MEMBER(task)->pulses[1] = 0;
}
