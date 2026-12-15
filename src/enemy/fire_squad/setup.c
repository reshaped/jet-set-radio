#include "enemy/enemy_movement.h"
#include "motion/angles.h"
#include "enemy/enemy_banks.h"
#include "enemy/enemy_sound.h"
#include "enemy/enemy_resources.h"
#include "ninja_memory.h"
#include "enemy/fire_squad/fire_squad.h"
#include "enemy/squad/member_setup.h"
#include "motion/allocate.h"
#include "archives/relocate.h"

#pragma opt_propagation off
void setup_fire_squad(Task *task, EnemySpawn *spawn)
{
    EnemyTask *enemy = (EnemyTask *)task;
    SquadTask *group;
    SquadRelay *relay;
    unsigned i;
    ChainPoint *last = 0;
    EnemyMember *member;
    unsigned offset;

    group = (SquadTask *)create_task(
        task, update_enemy_squad, 0, init_enemy_squad, destroy_enemy_squad,
        sizeof(SquadTask), allocate_effect_id(), 0);
    relay = (SquadRelay *)create_task(
        task, update_squad_relay, 0, init_squad_relay, destroy_squad_relay,
        sizeof(SquadRelay), allocate_effect_id(), 0);
    group->enemy = enemy;
    relay->owner = enemy;
    if (spawn->type == ENEMY_FLAME_ALT) {
        group->movement = &fire_squad_fast_movement;
        relay->timing = &fire_squad_fast_timing;
    } else {
        group->movement = &fire_squad_movement;
        relay->timing = &fire_squad_timing;
    }
    enemy->formation = fire_squad_formations[enemy->count - 1];
    enemy->chain = 0;
    njPushMatrixEx();
    njUnitMatrix(0);
    njTranslateEx(&enemy->position);
    rotate_y(enemy->rotation.y + ANGLE_HALF_TURN);
    i = 0;
    /* (char *)enemy->formation + offset is &enemy->formation[i] */
    offset = i << 1;
    offset += i;
    offset <<= 2;
    while (i < (unsigned)enemy->count) {
        member = MEMBER(
            create_task_with_arg(task, update_enemy_member, draw_enemy_member,
                                 init_fire_squad_member, destroy_enemy_member,
                                 sizeof(FireSquadMember), allocate_effect_id(),
                                 (void *)spawn->type, 0));
        member->group = group;
        member->point.next = 0;
        if (!i) {
            enemy->chain = &member->point;
        }
        if (last) {
            last->next = &member->point;
        }
        last = &member->point;
        last->index = i;
        transform_point((Vec3 *)((char *)enemy->formation + offset),
                        &last->position);
        last->goal.x = member->next_position.x = last->position.x;
        last->goal.y = member->next_position.y = last->position.y;
        last->goal.z = member->next_position.z = last->position.z;
        njMemCopy(&last->rotation, &enemy->rotation, sizeof(Angles));
        offset += sizeof(Vec3);
        ++i;
    }
    njPopMatrixEx();
}

#pragma opt_propagation on
void rebase_fire_squad(unsigned old_base, unsigned base)
{
    int i;
    relocate_model_ref(&fire_squad_models[0], old_base, base);
    relocate_model_ref(&fire_squad_lod, old_base, base);
    relocate_model_ref(&fire_squad_fast_model, old_base, base);
    relocate_model_ref(&fire_squad_fast_lod, old_base, base);
    for (i = 0; fire_squad_motions[i]; ++i) {
        relocate_motion_ref(fire_squad_models[0], &fire_squad_motions[i],
                            old_base, base);
    }
    relocate_model_ref(&fire_squad_part_models[0], old_base, base);
    relocate_model_ref(&fire_squad_part_models[1], old_base, base);
    relocate_model_ref(&fire_squad_part_models[2], old_base, base);
    relocate_model_ref(&fire_squad_part_models[3], old_base, base);
    relocate_model_ref(&fire_squad_tip_models[0], old_base, base);
    relocate_model_ref(&fire_squad_tip_models[1], old_base, base);
    relocate_model_ref(&fire_squad_tip_models[2], old_base, base);
    relocate_model_ref(&fire_squad_tip_models[3], old_base, base);
    relocate_model_ref(&fire_squad_tip_models[4], old_base, base);
    njMemCopy4(fire_squad_fast_motions, fire_squad_motions, 35);
    fire_squad_fast_motions[4] = fire_squad_motions[32];
    fire_squad_fast_motions[16] = fire_squad_motions[33];
    fire_squad_fast_motions[17] = fire_squad_motions[34];
}

int select_fire_squad_sound(int cue, int variant)
{
    switch (cue) {
    case ENEMY_CUE_WAKE:
        return 0x90000;
    case ENEMY_CUE_ATTACK:
        return 0x90001;
    case ENEMY_CUE_MOVE:
        if (variant == 1) {
            return ENEMY_SFX_MOVE_SOLO;
        }
        if (variant <= 3) {
            return ENEMY_SFX_MOVE_SMALL;
        }
        return ENEMY_SFX_MOVE_LARGE;
    case ENEMY_CUE_GROUP_ATTACK:
    case ENEMY_CUE_AIM:
    case ENEMY_CUE_DISPATCH:
    case ENEMY_CUE_ONISHIMA:
    case ENEMY_CUE_AIRBORNE:
        break;
    }
    return -1;
}

#pragma opt_common_subs off
void init_fire_squad_member(Task *task, void *arg)
{
    EnemyMember *m = MEMBER(task);
    FireSquadMember *fire = FIRE_SQUAD_MEMBER(task);
    m->textures = fire_squad_texture;
    if ((unsigned)arg == ENEMY_FLAME) {
        m->model = fire_squad_models[0];
        m->alternate_model = fire_squad_lod;
        m->motions = fire_squad_motions;
        m->before_draw = 0;
        fire->fast = 0;
    } else {
        m->model = fire_squad_fast_model;
        m->alternate_model = fire_squad_fast_lod;
        m->motions = fire_squad_fast_motions;
        m->before_draw = draw_fire_squad_member_target;
        fire->fast = 1;
    }
    m->actions = fire_squad_actions;
    m->animations = fire_squad_motion_steps;
    m->animation = m->previous_animation = MEMBER_ANIM_WAIT;
    m->started = 0;
    m->stride_frame = 0;
    m->blend_frame = m->overlay_frame = m->frame = 0;
    m->state = MEMBER_START;
    m->point.flags = ENEMY_WAIT_PATH | ENEMY_HIDDEN;
    m->sound = 0;
    m->shadow = enemy_shared_shadow;
    m->register_collision = register_fire_squad_member_collision;
    m->grab_slot = -1;
    m->turn_offsets = enemy_turn_offsets;
    m->action_offsets = enemy_action_offsets;
    m->action_ranges = enemy_action_ranges;
    m->turn_angle = enemy_turn_angles[0];
    m->point.bounds = &fire_squad_bounds;
    fire->source.position = &fire->points[0];
    fire->source.target = &fire->points[1];
    m->motion = allocate_motion(m->model, fire_squad_motions[0], 1);
    m->secondary = allocate_motion(m->model, fire_squad_motions[0], 1);
    m->segment = create_segment(task->id);
    m->probe[0] = m->probe[1] = m->probe[2] = 0;
    m->body = create_body(4, 5, 0, &enemy_capsule_model);
    m->alternate = m->body;
    m->extra = 0;
    m->collision = 0;
}
