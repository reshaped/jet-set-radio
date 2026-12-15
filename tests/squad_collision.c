#include <assert.h>
#include "enemy/squad/squad_member.h"
#include "collision/body_model.h"

void register_squad_member(SquadMember *member);

static SquadMember member;
static CollisionBody normal, alternate;
static Motion pose;
static Hit previous, result;
static int use_alternate, calls;

void register_body_motion(CollisionBody *body, Motion *motion, float frame,
                          Hit **hits, int id, Vec3 *points)
{
    assert(calls == 0);
    assert(body == (use_alternate ? &alternate : &normal));
    assert(motion == &pose && frame == 0 && id == 241 && !points);
    assert(hits == &member.body_hits && *hits == &previous);
    *hits = &result;
    ++calls;
}

void refresh_body_position(CollisionBody *body)
{
    assert(calls == 1 && member.body_hits == &result);
    assert(body == (use_alternate ? &normal : &alternate));
    ++calls;
}

static void check(unsigned flags, int alternate_expected)
{
    calls = 0;
    use_alternate = alternate_expected;
    member.point.flags = flags;
    member.body_hits = &previous;
    register_squad_member(&member);
    assert(calls == 2 && member.point.flags == flags);
    assert(member.body_hits == &result && member.hits == &previous);
}

int main(void)
{
    member.task.id = 241;
    member.body = &normal;
    member.alt_body = &alternate;
    member.pose = &pose;
    member.frame = 8.5F;
    member.hits = &previous;

    /* only FORMATION_SIGNAL with MEMBER_CAN_ATTACK registers the alternate
     * body. the last two checks set other bits as well, which change nothing */
    check(0, 0);
    check(MEMBER_CAN_ATTACK, 0);
    check(FORMATION_SIGNAL, 0);
    check(FORMATION_SIGNAL | MEMBER_CAN_ATTACK, 1);
    check(0x1080041, 0);
    check(0x1800041, 1);
    return 0;
}
