#include <assert.h>
#include "enemy/squad/squad_member.h"
#include "enemy/enemy_shared_effect.h"
#include "enemy/enemy_tracking.h"

static SquadMember member;
static SquadGroup squad;
static SquadActionTask controller;
static EnemyActionTiming action;
static EnemyTask owner;
static Player player;
static Motion effect_motion;
static SoundEffect sound;
static int can_target, finds, effects, mode, plays, deletes;

unsigned enemy_history_index;
Vec3 enemy_player_history[PLAYER_HISTORY];
int enemy_marker_animation_requested;
Motion *enemy_shared_motion_b = &effect_motion;

/* the beam takes its owner's type */
#define OWNER_TYPE 14

void create_enemy_beam_effect(Vec3 *p, Vec3 *target, int m, unsigned type,
                              int *result)
{
    assert(p != &member.point.position && p->x == -2 && p->y == 13 &&
           p->z == 4);
    assert(target == &enemy_player_history[enemy_history_index] &&
           type == OWNER_TYPE);
    /* a probe reports a blocked sight line */
    if (m == BEAM_PROBE) {
        assert(result == &member.aim_blocked);
        *result = 0;
    } else {
        assert(!result && !member.animation_started);
    }
    ++effects;
    mode = m;
}

Task *find_task(int id)
{
    assert(id == TASK_PLAYER);
    ++finds;
    return &player.task;
}

int enemy_can_target_player(void)
{
    return can_target;
}

SoundEffect *play_enemy_sound(Task *task, Vec3 *position, int code)
{
    assert(task == &member.task && position == &member.point.position &&
           code == 0x80004);
    ++plays;
    return &sound;
}

void delete_task(Task *task)
{
    assert(task == &sound.task);
    ++deletes;
}

int main(void)
{
    member.group = &squad;
    member.controller = &controller;
    member.point.position = (Vec3){-2, 3, 4};
    controller.action = &action;
    squad.owner = &owner;
    owner.type = OWNER_TYPE;
    action.warning_ticks = 3;
    action.repeat_ticks = 5;
    action.repeat_count = 2;
    member.action_timer = 5;
    member.repeats = 2;
    /* ENEMY_WAIT_PATH is a flag advance_member_action must keep */
    member.point.flags =
        ENEMY_ATTACK_PENDING | ENEMY_ATTACK_REQUEST | ENEMY_WAIT_PATH;
    /* the first shot turns overlay STANCE_ANIM_BASE_START to
     * STANCE_ANIM_BASE_LOOP, and any other to STANCE_ANIM_LAYER_LOOP */
    member.overlay = STANCE_ANIM_BASE_START;
    enemy_history_index = 29;
    advance_member_action(&member);
    assert(member.action_timer == 4 && !effects);
    advance_member_action(&member);
    assert(member.action_timer == 3 && effects == 1 && mode == BEAM_PROBE);
    assert(member.point.flags ==
               (ENEMY_ATTACK_PENDING | ENEMY_AIM_STARTED | ENEMY_AIM_PENDING |
                ENEMY_ATTACK_REQUEST | ENEMY_WAIT_PATH) &&
           member.point.position.y == 3);
    can_target = 1;
    advance_member_action(&member);
    assert(finds == 1 && enemy_marker_animation_requested && effects == 1);
    enemy_marker_animation_requested = 0;
    /* a boost while skating drops the aim */
    player.state = PLAYER_STATE_SKATE;
    player.boost_timer = 1;
    advance_member_action(&member);
    assert(finds == 2 && !enemy_marker_animation_requested &&
           member.point.flags == (ENEMY_ATTACK_PENDING | ENEMY_AIM_STARTED |
                                  ENEMY_ATTACK_REQUEST | ENEMY_WAIT_PATH));
    member.animation_started = 1;
    advance_member_action(&member);
    assert(effects == 2 && mode == BEAM_GROUND && member.repeats == 1 &&
           member.action_timer == 5);
    assert(member.overlay == STANCE_ANIM_BASE_LOOP &&
           member.effect_motion == &effect_motion && !member.effect_frame);
    assert(member.sound == &sound && plays == 1);
    member.action_timer = 1;
    member.point.flags |= ENEMY_AIM_PENDING;
    advance_member_action(&member);
    assert(effects == 3 && mode == BEAM_HIT && !member.repeats &&
           !member.action_timer);
    assert(member.point.flags == ENEMY_WAIT_PATH && !member.sound &&
           deletes == 1);
    member.action_timer = 1;
    member.repeats = 2;
    member.shot = ENEMY_FIRST_SHOT;
    member.point.flags = ENEMY_AIM_PENDING | ENEMY_AIM_STARTED;
    advance_member_action(&member);
    assert(effects == 4 && mode == BEAM_GROUND &&
           member.shot == ENEMY_REPEAT_SHOT &&
           member.overlay == STANCE_ANIM_LAYER_LOOP && plays == 2);
    return 0;
}
