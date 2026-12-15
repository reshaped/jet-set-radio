#include "enemy/squad/parachutist_member.h"
#include "enemy/enemy_shared_effect.h"
#include <assert.h>

void parachutist_member_track_target(Task *task);

int enemy_marker_requested, enemy_marker_animation_requested;
unsigned enemy_history_index = 29;
Vec3 enemy_player_history[30];
static Motion motion;
Motion *enemy_shared_motion_b = &motion;

static ParachutistMember member;
static SquadTask squad;
static EnemyTask owner;
static SoundEffect sound;
static EnemyActionTiming timing;
static Player player;
static int turns, effects, sounds, effect_mode, targetable = 1;

void turn_enemy_member(Task *task)
{
    assert(enemy_marker_requested && task == &member.member.task);
    ++turns;
}

int enemy_can_target_player(void)
{
    return targetable;
}

Task *find_task(int id)
{
    assert(id == TASK_PLAYER);
    return (Task *)&player;
}

void create_enemy_beam_effect(Vec3 *origin, Vec3 *target, int mode,
                              unsigned type, int *result)
{
    assert(origin->x == 1.0F && origin->y == 12.0F && origin->z == 3.0F);
    assert(target == &enemy_player_history[29]);
    assert(type == owner.type);
    assert(result == (mode == BEAM_PROBE ? &member.member.aim_blocked : 0));
    effect_mode = mode;
    ++effects;
}

struct SoundEffect *play_enemy_sound(Task *parent, Vec3 *position, int code)
{
    assert(parent == &member.member.task);
    assert(position == &member.member.point.position);
    assert(code == 0x7000d);
    ++sounds;
    return &sound;
}

int main(void)
{
    EnemyMember *m = &member.member;
    member.timing = &timing;
    timing.warning_ticks = 5;
    timing.repeat_count = 2;
    timing.repeat_ticks = 3;
    timing.initial_ticks = 14;
    m->group = &squad;
    squad.enemy = &owner;
    owner.type = 12;
    m->point.position = (Vec3){1.0F, 2.0F, 3.0F};
    m->action_timer = 7;
    parachutist_member_track_target(&m->task);
    assert(!effects && turns == 1);
    parachutist_member_track_target(&m->task);
    assert(effects == 1 && effect_mode == BEAM_PROBE);
    assert(m->point.flags == (ENEMY_AIM_PENDING | ENEMY_AIM_STARTED));
    parachutist_member_track_target(&m->task);
    assert(effects == 1 && enemy_marker_animation_requested == 1);
    enemy_marker_animation_requested = 0;
    targetable = 0;
    parachutist_member_track_target(&m->task);
    assert(!enemy_marker_animation_requested &&
           m->point.flags == ENEMY_AIM_STARTED);
    targetable = 1;
    player.state = PLAYER_STATE_SKATE;
    player.boost_timer = 1;
    m->point.flags = ENEMY_AIM_PENDING | ENEMY_AIM_STARTED;
    parachutist_member_track_target(&m->task);
    assert(!enemy_marker_animation_requested &&
           m->point.flags == ENEMY_AIM_STARTED);
    player.state = PLAYER_STATE_IDLE;
    m->aim_blocked = 1;
    m->point.flags = ENEMY_AIM_PENDING | ENEMY_AIM_STARTED;
    parachutist_member_track_target(&m->task);
    assert(!enemy_marker_animation_requested &&
           m->point.flags == ENEMY_AIM_STARTED);
    m->aim_blocked = 0;
    m->point.flags =
        ENEMY_ATTACK_PENDING | ENEMY_AIM_PENDING | ENEMY_AIM_STARTED;
    m->action_timer = 1;
    m->action_data[0] = 1;
    m->action_data[1] = 2;
    parachutist_member_track_target(&m->task);
    assert(effects == 2 && effect_mode == BEAM_GROUND && sounds == 1);
    assert(m->sound_b == &sound);
    assert(!m->action_data[0] && m->action_data[1] == 1 &&
           m->action_timer == 3);
    assert(m->animation == PARA_ANIM_EFFECT && m->effect_motion == &motion);
    m->action_timer = 1;
    parachutist_member_track_target(&m->task);
    assert(effects == 3 && effect_mode == BEAM_HIT && sounds == 1);
    assert(m->action_data[1] == 2 && m->action_timer == 14 && !m->point.flags);
    m->action_timer = 1;
    m->point.flags = ENEMY_ATTACK_REQUEST;
    parachutist_member_track_target(&m->task);
    assert(!m->point.flags && m->state == PARA_FINISH_ACTION &&
           !m->action_timer);
    m->state = PARA_TRACK_TARGET;
    m->action_timer = 1;
    m->point.flags = ENEMY_ATTACK_REQUEST;
    owner.flags = ENEMY_ATTACK_REQUEST;
    parachutist_member_track_target(&m->task);
    assert(m->point.flags == ENEMY_ATTACK_REQUEST &&
           m->state == PARA_TRACK_TARGET && !m->action_timer);
    return 0;
}
