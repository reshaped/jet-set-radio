#include "enemy/enemy_banks.h"
#include "motion/angles.h"
#include "enemy/enemy_sound.h"
#include "enemy/enemy_resources.h"
#include "enemy/squad/member_assets.h"
#include "enemy/squad/squad_action.h"
#include "enemy/squad/parachutist_member.h"

void init_parachutist_member(Task *);

#pragma opt_propagation off
void setup_parachutist_squad(Task *task, EnemySpawn *spawn)
{
    EnemyTask *enemy = (EnemyTask *)task;
    unsigned i;
    ChainPoint *previous = 0;
    Vec3 *start, **offsets;
    ParachutistMember *member;
    SquadActionTask *controller;
    SquadTask *squad;
    unsigned offset;

    squad = SQUAD(create_task(task, update_enemy_squad, 0, init_enemy_squad,
                              destroy_enemy_squad, sizeof(SquadTask),
                              allocate_effect_id(), 0));
    controller = (SquadActionTask *)create_task(
        task, update_squad_action, 0, init_squad_action, destroy_squad_action,
        sizeof(SquadActionTask), allocate_effect_id(), 0);
    squad->enemy = enemy;
    squad->movement = &parachutist_movement;
    controller->owner = enemy;
    controller->action = &parachutist_timing;
    enemy->formation = parachutist_formations[enemy->count - 1];
    enemy->chain = 0;
    offsets = parachutist_offsets;
    start = offsets[enemy->count - 1];
    njPushMatrixEx();
    njUnitMatrix(0);
    njTranslateEx(&enemy->position);
    rotate_y(enemy->rotation.y + ANGLE_HALF_TURN);
    /* offset is member i's byte offset into enemy->formation */
    i = 0;
    offset = i << 1;
    offset = (offset + i) << 2;
    while (i < (unsigned)enemy->count) {
        member = (ParachutistMember *)create_task(
            task, update_enemy_member, draw_enemy_member,
            init_parachutist_member, destroy_enemy_member,
            sizeof(ParachutistMember), allocate_effect_id(), 0);
        member->member.group = squad;
        member->timing = &parachutist_timing;
        member->member.point.next = 0;
        if (!i) {
            enemy->chain = &member->member.point;
        }
        if (previous) {
            previous->next = &member->member.point;
        }
        previous = &member->member.point;
        previous->index = i;
        transform_point((Vec3 *)((char *)enemy->formation + offset),
                        &previous->goal);
        njMemCopy(&previous->rotation, &enemy->rotation, sizeof(Angles));
        transform_point(start++, &previous->position);
        offset += sizeof(Vec3);
        ++i;
    }
    njPopMatrixEx();
}

#pragma opt_propagation on
void rebase_parachutist(unsigned old_base, unsigned base)
{
    int i;

    relocate_model_ref(&parachutist_models[0], old_base, base);
    relocate_model_ref(&parachutist_model_alt, old_base, base);
    for (i = 0; parachutist_motions[i]; ++i) {
        relocate_motion_ref(parachutist_models[0], &parachutist_motions[i],
                            old_base, base);
    }
    relocate_model_ref(&parachutist_part_models[0], old_base, base);
    relocate_model_ref(&parachutist_part_model_alt, old_base, base);
    relocate_motion_ref(parachutist_part_models[0], &parachutist_part_motion,
                        old_base, base);
    relocate_model_ref(&parachutist_extra_models[0], old_base, base);
    relocate_model_ref(&parachutist_extra_model_alt, old_base, base);
    relocate_motion_ref(parachutist_extra_models[0], &parachutist_extra_motion,
                        old_base, base);
    relocate_model_ref(&parachutist_detail_models[0], old_base, base);
    relocate_model_ref(&parachutist_detail_alt, old_base, base);
}

int select_parachutist_sound(int cue, int variant)
{
    switch (cue) {
    case ENEMY_CUE_WAKE:
        if (rand() / RAND_RANGE < 0.5F) {
            return 0x70000;
        }
        return 0x70001;
    case ENEMY_CUE_AIM:
        return 0x70003;
    case ENEMY_CUE_MOVE:
        if (variant == 1) {
            return ENEMY_SFX_MOVE_SOLO;
        }
        if (variant <= 3) {
            return ENEMY_SFX_MOVE_SMALL;
        }
        return ENEMY_SFX_MOVE_LARGE;
    case ENEMY_CUE_AIRBORNE:
        return 0x7000e;
    case ENEMY_CUE_GROUP_ATTACK:
    case ENEMY_CUE_DISPATCH:
    case ENEMY_CUE_ATTACK:
    case ENEMY_CUE_ONISHIMA:
    default:
        return -1;
    }
}

#pragma opt_common_subs off
void init_parachutist_member(Task *task)
{
    EnemyMember *m = MEMBER(task);

    m->textures = parachutist_texture;
    m->model = parachutist_models[0];
    m->alternate_model = parachutist_model_alt;
    m->motions = parachutist_motions;
    m->actions = parachutist_actions;
    m->animations = parachutist_motion_steps;
    m->animation = m->previous_animation = PARA_ANIM_START;
    m->started = 0;
    m->stride_frame = 0;
    m->blend_frame = m->overlay_frame = m->frame = 0;
    m->state = MEMBER_START;
    m->point.flags = (MEMBER_PART_ACTIVE | ENEMY_HIDDEN | ENEMY_WAIT_PATH);
    m->sound = 0;
    m->vertical_speed = 0;
    m->point.speed = 0;
    m->shadow = enemy_shared_shadow;
    m->register_collision = 0;
    m->before_draw = 0;
    m->grab_slot = -1;
    m->turn_offsets = enemy_turn_offsets;
    m->action_offsets = enemy_action_offsets;
    m->action_ranges = enemy_action_ranges;
    m->turn_angle = enemy_turn_angles[0];
    m->point.bounds = &enemy_bounds;
    m->effect_texture = enemy_shared_texture;
    m->effect_model = enemy_shared_model_b;
    m->effect_motion = 0;
    m->targets = &parachutist_joint_targets;
    m->motion = allocate_motion(m->model, parachutist_motions[0], 1);
    m->secondary = allocate_motion(m->model, parachutist_motions[0], 1);
    m->segment = create_segment(task->id);
    m->body = create_body(16, 5, 0, &enemy_capsule_model);
    m->alternate = m->body;
    m->extra = 0;
}
