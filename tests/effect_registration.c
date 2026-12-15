#include <assert.h>
#include "enemy/squad/member_effect.h"
#undef EFFECT
#include "enemy/enemy_shared_effect.h"

static MemberEffect member;
static EnemyEffect enemy;
static Player player;
static BodyPart parts[2];
static CollisionBody enemy_body, member_body;
static Motion overlay, base;
static int member_calls, phase;

Task *find_task(int id)
{
    assert(phase == 0 && id == TASK_PLAYER);
    phase = 1;
    return &player.task;
}

int njPushMatrixEx(void)
{
    Vec3 *pos = &parts[0].position;
    assert(phase == 1);
    assert(pos->x == 4 && pos->y == -2 && pos->z == 8);
    phase = 2;
    return 1;
}

void njTranslateEx(Vec3 *position)
{
    assert(phase == 2 && position == &player.effect_position);
    phase = 3;
}

void register_body_motion(CollisionBody *body, Motion *motion, float frame,
                          Hit **hits, int id, Vec3 *points)
{
    assert(!points);
    if (body == &member_body) {
        assert(!phase && id == 301 && hits == &member.body_hits);
        assert(motion == &overlay && frame == 7.25F);
        ++member_calls;
    } else {
        assert(phase == 3 && body == &enemy_body && hits == &enemy.body_hits);
        assert(id == 302 && !motion && frame == 0);
        phase = 4;
    }
}

int njPopMatrixEx(void)
{
    assert(phase == 4);
    phase = 5;
    return 1;
}

int main(void)
{
    member.task.id = 301;
    member.body = &member_body;
    member.motion = &base;
    member.overlay = &overlay;
    member.overlay_frame = 7.25F;
    member.color.alpha = -0.4F;
    register_member_effect(&member.task);
    member.color.alpha = -0.3F;
    register_member_effect(&member.task);
    member.color.alpha = -0.29F;
    member.overlay = 0;
    register_member_effect(&member.task);
    assert(!member_calls);
    member.overlay = &overlay;
    register_member_effect(&member.task);
    assert(member_calls == 1);

    enemy.task.id = 302;
    enemy.body = &enemy_body;
    enemy_body.parts = parts;
    enemy.origin = (Vec3){4, -2, 8};
    parts[1].position.x = 16;
    register_enemy_effect_body(&enemy.task);
    assert(phase == 5 && parts[1].position.x == 16);
    return 0;
}
