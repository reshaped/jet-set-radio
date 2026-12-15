#include <assert.h>
#include "enemy/squad/pack.h"
#include "enemy/enemy_sound.h"

void pack_member_airborne(Task *);

static EnemyMember member;
static SquadTask squad;
static EnemyTask enemy;
static SoundEffect effect;
static unsigned flags_after_move, flags_after_grab;
static int phase, grabbed, plays, play_fails;

void check_member_contact(Task *task)
{
    assert(task == &member.task && phase == 0);
    phase = 1;
}

float move_airborne_member(Task *task)
{
    assert(task == &member.task && phase == 1);
    member.point.flags = flags_after_move;
    phase = 2;
    return 0.25F;
}

int try_member_grab(Task *task, PairHit *pair)
{
    assert(task == &member.task && !pair && phase == 2);
    assert(member.point.flags & ENEMY_PLAYER_CONTACT);
    member.point.flags = flags_after_grab;
    phase = 3;
    return grabbed;
}

static void check_landing(void)
{
    assert(member.state == DOG_BEGIN_JUMP &&
           member.animation == DOG_ANIM_TAKEOFF);
    assert(member.point.rotation.x == 0 && member.point.speed == 0);
    assert(member.point.rotation.y == 13 && member.point.rotation.z == -20);
}

SoundEffect *play_enemy_cue_sound(Task *task, Vec3 *position, int type, int cue,
                                  int variant)
{
    assert(task == &member.task && position == &member.point.position);
    assert(type == 23 && cue == ENEMY_CUE_ATTACK && variant == 1);
    assert(phase == ((flags_after_move & ENEMY_PLAYER_CONTACT) ? 3 : 2) &&
           !member.sound);
    check_landing();
    ++plays;
    return play_fails ? 0 : &effect;
}

static void run(unsigned after_move, int grab, unsigned after_grab)
{
    member.state = 18;
    member.animation = 7;
    member.point.rotation = (Angles){17, 13, -20};
    member.point.speed = 1.5F;
    phase = plays = 0;
    flags_after_move = after_move;
    grabbed = grab;
    flags_after_grab = after_grab;
    pack_member_airborne(&member.task);
    assert(phase == ((after_move & ENEMY_PLAYER_CONTACT) ? 3 : 2));
    assert(member.point.flags ==
           ((after_move & ENEMY_PLAYER_CONTACT) ? after_grab : after_move));
}

static void check_unchanged(void)
{
    assert(member.state == 18 && member.animation == 7);
    assert(member.point.rotation.x == 17 && member.point.speed == 1.5F);
    assert(!member.sound && !plays);
}

int main(void)
{
    member.group = &squad;
    squad.enemy = &enemy;
    enemy.type = 23;

    /* a pack member stays in the air while ENEMY_AIRBORNE holds, or when its
     * grab succeeds */
    run(ENEMY_AIRBORNE, 0, 0);
    check_unchanged();
    run(ENEMY_PLAYER_CONTACT, 1, 0);
    check_unchanged();
    run(ENEMY_PLAYER_CONTACT, 0, ENEMY_AIRBORNE);
    check_unchanged();

    /* a grab that fails can clear ENEMY_AIRBORNE, and the member then lands
     * on the same tick. a landing sound that fails to play leaves member.sound
     * null, so the next landing plays one again */
    play_fails = 1;
    run(ENEMY_AIRBORNE | ENEMY_PLAYER_CONTACT, 0, ENEMY_PLAYER_CONTACT);
    check_landing();
    assert(plays == 1 && !member.sound);
    play_fails = 0;
    run(0, 0, 0);
    check_landing();
    assert(plays == 1 && member.sound == &effect);
    run(ENEMY_PLAYER_CONTACT, 0, ENEMY_PLAYER_CONTACT);
    check_landing();
    assert(!plays && member.sound == &effect);
    return 0;
}
