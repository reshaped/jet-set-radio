#include "enemy/enemy_banks.h"
#include "motion/angles.h"
#include "enemy/enemy_sound.h"
#include "draw/matrix.h"
#include "ninja_memory.h"
#include "enemy/karate/karate.h"
#include "sound/effect_ids.h"
#include "task/draw.h"
#include "motion/allocate.h"
#include "archives/relocate.h"

#pragma opt_propagation off
void setup_enemy_guard(Task *task, EnemySpawn *spawn)
{
    EnemyTask *enemy = (EnemyTask *)task;
    SquadTask *group;
    unsigned i;
    ChainPoint *last = 0;
    EnemyMember *member;
    unsigned offset;

    (void)spawn;
    group = (SquadTask *)create_task(
        task, update_enemy_guard, 0, init_enemy_guard, destroy_enemy_guard,
        sizeof(SquadTask), allocate_effect_id(), 0);
    group->enemy = enemy;
    group->movement = &guard_movement;
    enemy->count = 1;
    enemy->formation = guard_formations[enemy->count - 1];
    enemy->chain = 0;

    njPushMatrixEx();
    njUnitMatrix(0);
    njTranslateEx(&enemy->position);
    rotate_y(enemy->rotation.y + ANGLE_HALF_TURN);
    i = 0;
    /* offset is member i's byte offset into enemy->formation */
    offset = i << 1;
    offset += i;
    offset <<= 2;
    while (i < (unsigned)enemy->count) {
        member = (EnemyMember *)create_task(
            task, update_enemy_member, draw_enemy_member, init_guard_member,
            destroy_guard_member, sizeof(GuardMember), allocate_effect_id(), 0);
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
void rebase_enemy_guard(unsigned old_base, unsigned base)
{
    int i = 0;
    relocate_model_ref(&karate_models[0], old_base, base);
    relocate_model_ref(&karate_lod_model, old_base, base);
    relocate_model_ref(&karate_raised_model, old_base, base);
    relocate_model_ref(&karate_raised_lod_model, old_base, base);
    relocate_model_ref(&karate_low_model, old_base, base);
    relocate_model_ref(&karate_low_lod_model, old_base, base);
    relocate_model_ref(&karate_shadow, old_base, base);
    for (; karate_motions[i]; ++i) {
        relocate_motion_ref(karate_models[0], &karate_motions[i], old_base,
                            base);
    }
    relocate_model_ref(&karate_extra_model, old_base, base);
    for (i = 0; karate_extra_motions[i]; ++i) {
        relocate_motion_ref(karate_extra_model, &karate_extra_motions[i],
                            old_base, base);
    }
}

int select_guard_sound(int cue, int variant)
{
    switch (cue) {
    case ENEMY_CUE_WAKE:
        return GUARD_SFX_WAKE;
    case ENEMY_CUE_GROUP_ATTACK:
    case ENEMY_CUE_AIM:
        break;
    case ENEMY_CUE_DISPATCH:
        return GUARD_SFX_DISPATCH;
    case ENEMY_CUE_ATTACK:
        return GUARD_SFX_ATTACK;
    case ENEMY_CUE_MOVE:
        return GUARD_SFX_MOVE;
    }
    return -1;
}

#pragma opt_common_subs off
void init_guard_member(Task *task)
{
    EnemyMember *m = MEMBER(task);
    m->textures = karate_texture;
    m->model = karate_models[0];
    m->alternate_model = karate_lod_model;
    m->motions = karate_motions;
    m->actions = guard_actions;
    m->animations = guard_motions;
    m->animation = m->previous_animation = MEMBER_ANIM_WAIT;
    m->started = 0;
    m->stride_frame = 0;
    m->blend_frame = m->overlay_frame = m->frame = 0;
    m->state = MEMBER_START;
    m->point.flags = ENEMY_WAIT_PATH | ENEMY_HIDDEN;
    m->shadow = karate_shadow;
    m->register_collision = register_guard_collision;
    m->before_draw = draw_guard_extra;
    m->point.bounds = &guard_bounds;
    m->sound = 0;
    m->sound_b = 0;
    GUARD(task)->extra_model = karate_extra_model;
    GUARD(task)->first = GUARD(task)->second = 0;
    m->motion = allocate_motion(m->model, karate_motions[0], 1);
    m->secondary = allocate_motion(m->model, karate_motions[0], 1);
    m->segment = create_segment(task->id);
    m->probe[0] = m->probe[1] = m->probe[2] = 0;
    m->body = create_body(4, 5, 0, &guard_capsule_model);
    m->alternate = create_body(4, 5, 0, &guard_alt_capsule_model);
    m->extra = create_body(32, 1, 0, &guard_sphere_model);
    m->collision = 0;
}

void destroy_guard_member(Task *task)
{
    syFree(MEMBER(task)->motion);
    syFree(MEMBER(task)->secondary);
    free_segment(MEMBER(task)->segment);
    free_body(MEMBER(task)->body);
    free_body(MEMBER(task)->alternate);
    free_body(MEMBER(task)->extra);
    free_effect_id(task->id);
}
