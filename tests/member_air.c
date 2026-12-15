#include <assert.h>
#include "player/player.h"
#include "enemy/squad/bomb_member.h"
#include "enemy/enemy_sound.h"

void bomb_member_airborne(Task *);

static BombMember actor;
static EnemyTask enemy;
static SquadTask squad;
static Player player;
static SoundEffect sound;
static Task pulses[2];
static int jumps, moves, contacts, grab_tries, grabbed, sounds, action;
static int distances, registered, effects, deleted;
static float distance;

static Task *task = &actor.member.task;

void start_member_jump(Task *t)
{
    assert(t == task);
    ++jumps;
}

float move_airborne_member(Task *t)
{
    assert(t == task);
    ++moves;
    return 0;
}

void check_member_contact(Task *t)
{
    assert(t == task);
    ++contacts;
}

int try_member_grab(Task *t, PairHit *pair)
{
    assert(t == task && !pair);
    ++grab_tries;
    return grabbed;
}

SoundEffect *play_enemy_cue_sound(Task *t, Vec3 *position, int type, int which,
                                  int variant)
{
    assert(t == task && position == &actor.member.point.position);
    assert((unsigned)type == enemy.type && variant == 1);
    action = which;
    ++sounds;
    return &sound;
}

float njDistanceP2P(Vec3 *a, Vec3 *b)
{
    assert(a == &player.position && b == &actor.member.point.position);
    ++distances;
    return distance;
}

void register_bomb_member_segment(Task *t)
{
    assert(t == task && actor.member.state == BOMB_IDLE &&
           actor.member.animation == BOMB_ANIM_EXTRA);
    ++registered;
}

void create_enemy_impact_effect(Vec3 *position, int type)
{
    assert(position == &actor.member.point.position && !type);
    ++effects;
}

void delete_task(Task *t)
{
    assert(deleted < 2 && t == &pulses[deleted]);
    ++deleted;
}

int main(void)
{
    EnemyMember *m = &actor.member;
    m->group = &squad;
    squad.enemy = &enemy;
    enemy.player = &player;
    enemy.type = 8;
    squad_jump_start(task);
    assert(m->animation == MEMBER_ANIM_JUMP && m->state == MEMBER_AIRBORNE &&
           jumps == 1 && moves == 1);
    assert(sounds == 1 && action == ENEMY_CUE_ATTACK && m->sound == &sound);
    squad_jump_start(task);
    assert(sounds == 1 && jumps == 2 && moves == 2);

    m->sound = 0;
    m->point.flags = ENEMY_PLAYER_CONTACT;
    grabbed = 1;
    squad_jump_air(task);
    assert(grab_tries == 1 && m->state == MEMBER_AIRBORNE && moves == 3 &&
           contacts == 1);
    grabbed = 0;
    m->point.flags = ENEMY_PLAYER_CONTACT | ENEMY_AIRBORNE;
    squad_jump_air(task);
    assert(grab_tries == 2 && m->state == MEMBER_AIRBORNE && sounds == 1);
    m->point.speed = 12.0F;
    m->point.rotation.x = 500;
    m->point.flags = ENEMY_PLAYER_CONTACT;
    squad_jump_air(task);
    assert(grab_tries == 3 && m->state == MEMBER_FALL &&
           m->animation == MEMBER_ANIM_START_GRAB);
    assert(!m->point.rotation.x && !m->point.speed &&
           m->point.flags == (ENEMY_PLAYER_CONTACT | MEMBER_ATTACHED));
    assert(sounds == 2 && action == ENEMY_CUE_AIRBORNE && m->sound == &sound);

    m->state = MEMBER_AIRBORNE;
    m->point.flags = ENEMY_AIRBORNE;
    bomb_member_airborne(task);
    assert(m->state == MEMBER_AIRBORNE && moves == 6 && contacts == 4 &&
           !distances);
    m->sound = 0;
    m->point.flags = 0;
    distance = 15.1F;
    bomb_member_airborne(task);
    assert(distances == 1 && !registered && !effects &&
           m->state == MEMBER_FALL);
    assert(sounds == 3 && action == ENEMY_CUE_ATTACK && m->sound == &sound);
    distance = 15.0F;
    bomb_member_airborne(task);
    assert(distances == 2 && registered == 1 && effects == 1 && !deleted);
    m->point.flags = ENEMY_PLAYER_CONTACT;
    actor.pulses[0] = pulses;
    actor.pulses[1] = pulses + 1;
    bomb_member_airborne(task);
    assert(distances == 2 && registered == 2 && effects == 2 && deleted == 2);

    enemy.type = ENEMY_BOMBER_ALT;
    m->sound = 0;
    bomb_member_airborne(task);
    assert(grab_tries == 4 && m->state == MEMBER_FALL && registered == 2);
    assert(action == ENEMY_CUE_AIRBORNE && sounds == 4 && moves == 10 &&
           contacts == 8);
    return 0;
}
