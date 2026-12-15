#include "enemy/enemy_banks.h"
#include "motion/angles.h"
#include "enemy/enemy_sound.h"
#include "enemy/enemy_resources.h"
#include "enemy/squad/member_assets.h"
#include "enemy/squad/relay.h"

#pragma opt_propagation off
void setup_riot_police_wide(Task *task, EnemySpawn *spawn)
{
    EnemyTask *enemy = (EnemyTask *)task;
    SquadTask *squad;
    SquadCycle *cycle;
    unsigned i;
    ChainPoint *previous = 0;
    EnemyMember *member;
    unsigned offset;

    (void)spawn;
    squad = SQUAD(create_task(task, update_enemy_squad, 0, init_enemy_squad,
                              destroy_enemy_squad, sizeof(SquadTask),
                              allocate_effect_id(), 0));
    cycle = (SquadCycle *)create_task(
        task, update_squad_cycle, 0, init_squad_cycle, destroy_squad_cycle,
        sizeof(SquadCycle), allocate_effect_id(), 0);
    squad->enemy = enemy;
    squad->movement = &riot_police_wide_movement;
    cycle->owner = enemy;
    cycle->timing = &riot_police_wide_timing;
    enemy->formation = riot_police_wide_formations[enemy->count - 1];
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
        member = MEMBER(
            create_task(task, update_enemy_member, draw_enemy_member,
                        init_riot_police_member_wide, destroy_enemy_member,
                        sizeof(EnemyMember), allocate_effect_id(), 0));
        member->group = squad;
        member->point.next = 0;
        if (!i) {
            enemy->chain = &member->point;
        }
        if (previous) {
            previous->next = &member->point;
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

int select_riot_police_wide_sound(int cue, int variant)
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
    case ENEMY_CUE_AIM:
        return 0x10006;
    case ENEMY_CUE_DISPATCH:
        return 0x10007;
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

#pragma opt_common_subs off
void init_riot_police_member_wide(Task *task)
{
    JointPoints **targets;
    EnemyMember *m = MEMBER(task);

    m->textures = riot_police_texture;
    m->model = riot_police_vehicle;
    m->alternate_model = riot_police_vehicle_alt;
    m->motions = riot_police_vehicle_motions;
    m->actions = riot_police_wide_actions;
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
    m->grab_slot = -1;
    m->turn_offsets = enemy_turn_offsets;
    m->action_offsets = enemy_action_offsets;
    m->action_ranges = enemy_action_ranges;
    m->turn_angle = enemy_turn_angles[0];
    m->point.bounds = &enemy_bounds;
    m->effect_texture = enemy_shared_texture;
    m->effect_model = enemy_shared_model_c;
    m->effect_motion = 0;
    /* nothing reads targets. the chained assignment is for the original's
     * bytes. it keeps the load of riot_police_motions[0] in the delay slot of
     * the first allocate_motion call */
    m->targets = targets = &riot_police_joint_targets;
    m->motion = allocate_motion(m->model, riot_police_motions[0], 1);
    m->secondary = allocate_motion(m->model, riot_police_motions[0], 1);
    m->segment = create_segment(task->id);
    m->probe[0] = m->probe[1] = m->probe[2] = 0;
    m->body = create_body(16, 5, 0, &enemy_capsule_model);
    m->alternate = m->body;
    m->extra = 0;
    m->collision = 0;
}
