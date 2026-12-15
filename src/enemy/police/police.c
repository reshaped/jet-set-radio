#include "enemy/enemy_movement.h"
#include "motion/angles.h"
#include "enemy/enemy_banks.h"
#include "enemy/enemy_sound.h"
#include "enemy/enemy_resources.h"
#include "enemy/enemy_vehicle.h"
#include "runtime.h"
#include "draw/matrix.h"
#include "ninja_memory.h"
#include "enemy/squad/enemy_member.h"
#include "sound/effect_ids.h"
#include "task/draw.h"
#include "archives/relocate.h"
#include "motion/allocate.h"

#pragma opt_propagation off
void setup_police(Task *task, EnemySpawn *spawn)
{
    EnemyTask *enemy = (EnemyTask *)task;
    SquadTask *group;
    EnemyAttack *attack;
    unsigned i;
    ChainPoint *last = 0;
    EnemyMember *member;
    unsigned offset;

    (void)spawn;
    group = (SquadTask *)create_task(
        task, update_enemy_squad, 0, init_enemy_squad, destroy_enemy_squad,
        sizeof(SquadTask), allocate_effect_id(), 0);
    attack = (EnemyAttack *)create_task(
        task, update_squad_attack, 0, init_squad_attack, destroy_squad_attack,
        sizeof(EnemyAttack), allocate_effect_id(), 0);
    group->enemy = enemy;
    group->movement = &police_movement;
    attack->enemy = enemy;
    attack->timing = &police_timing;
    attack->timing->movement_interval = &group->movement->interval;
    enemy->formation = police_formations[enemy->count - 1];
    enemy->chain = 0;

    njPushMatrixEx();
    njUnitMatrix(0);
    njTranslateEx(&enemy->position);
    rotate_z(enemy->rotation.z);
    rotate_y(enemy->rotation.y + ANGLE_HALF_TURN);
    rotate_x(enemy->rotation.x);
    /* offset is member i's byte offset into enemy->formation */
    i = 0;
    offset = i << 1;
    offset += i;
    offset <<= 2;
    while (i < (unsigned)enemy->count) {
        member = (EnemyMember *)create_task(
            task, update_enemy_member, draw_enemy_member, init_police,
            destroy_enemy_member, sizeof(EnemyMember), allocate_effect_id(), 0);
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
void rebase_police(unsigned old_base, unsigned base)
{
    int i = 0;
    relocate_model_ref(&police_models[0], old_base, base);
    relocate_model_ref(&police_lod_model, old_base, base);
    relocate_model_ref(&police_vehicle, old_base, base);
    relocate_model_ref(&police_vehicle_alt, old_base, base);
    for (; police_motions[i]; ++i) {
        relocate_motion_ref(police_models[0], &police_motions[i], old_base,
                            base);
    }
    njMemCopy4(police_vehicle_motions, police_motions,
               sizeof police_vehicle_motions / sizeof *police_vehicle_motions);
    /* VEHICLE_CLIP_IDLE is the clip vehicle_motion_idle starts */
    police_vehicle_motions[VEHICLE_CLIP_IDLE] = police_vehicle_motions[32];
}

int select_police_sound(int cue, int variant)
{
    float choice;
    switch (cue) {
    case ENEMY_CUE_WAKE:
        choice = rand() / RAND_RANGE;
        if (choice <= 0.33F) {
            return 0;
        }
        if (choice <= 0.66F) {
            return 1;
        }
        return 2;
    case ENEMY_CUE_GROUP_ATTACK:
        if (variant == 1) {
            return 8;
        }
        if (variant <= 3) {
            return 9;
        }
        return 10;
    case ENEMY_CUE_DISPATCH:
        return 4;
    case ENEMY_CUE_ATTACK:
        return 5;
    case ENEMY_CUE_MOVE:
        if (variant == 1) {
            return ENEMY_SFX_MOVE_SOLO;
        }
        if (variant <= 3) {
            return ENEMY_SFX_MOVE_SMALL;
        }
        return ENEMY_SFX_MOVE_LARGE;
    case ENEMY_CUE_AIRBORNE:
        return 13;
    }
    return -1;
}

#pragma opt_common_subs off
void init_police(Task *task)
{
    EnemyMember *m = MEMBER(task);
    m->textures = police_texture;
    m->model = police_models[0];
    m->alternate_model = police_lod_model;
    m->motions = police_motions;
    m->actions = police_actions;
    m->animations = police_motion_steps;
    m->animation = m->previous_animation = MEMBER_ANIM_WAIT;
    m->started = 0;
    m->stride_frame = 0;
    m->blend_frame = m->overlay_frame = m->frame = 0;
    m->state = MEMBER_START;
    m->point.flags = ENEMY_WAIT_PATH | ENEMY_HIDDEN;
    m->shadow = enemy_shared_shadow;
    m->register_collision = 0;
    m->before_draw = 0;
    m->point.bounds = &enemy_bounds;
    m->grab_slot = -1;
    m->turn_offsets = enemy_turn_offsets;
    m->action_offsets = enemy_action_offsets;
    m->action_ranges = enemy_action_ranges;
    m->turn_angle = enemy_turn_angles[0];
    m->motion = allocate_motion(m->model, police_motions[0], 1);
    m->secondary = allocate_motion(m->model, police_motions[0], 1);
    m->segment = create_segment(task->id);
    m->probe[0] = create_segment(task->id);
    m->probe[1] = create_segment(task->id);
    m->probe[2] = create_segment(task->id);
    m->body = create_body(4, 5, 0, &enemy_capsule_model);
    m->alternate = create_body(4, 5, 0, &enemy_alt_capsule_model);
    m->extra = create_body(4, 1, 0, &enemy_sphere_model);
    m->collision = create_collision_group(&enemy_panel_model);
}
