#include <assert.h>
#include <math.h>
#include <string.h>
#include "player/player.h"
#include "enemy/squad/enemy_member.h"

static Player player;
static EnemyTask enemy;
static SquadTask squad;
static EnemyMember member;
static Vec3 turns[] = {{1, 2, 3}, {4, 5, 6}};
static int can_target, obstacle, obstacle_checks, depth, yaw;

static void reset(int slot)
{
    int i;
    memset(&member, 0, sizeof(member));
    enemy.player = &player;
    squad.enemy = &enemy;
    member.group = &squad;
    member.point.position = (Vec3){1, 2, 3};
    member.point.rotation = (Angles){10, 20, 30};
    member.point.flags = MEMBER_GRABBING | ENEMY_AIRBORNE |
                         ENEMY_PLAYER_CONTACT | ENEMY_ATTACK_REQUEST;
    member.turn_offsets = turns;
    member.turn_angle = 0x4000;
    member.grab_slot = slot;
    member.state = MEMBER_CHECK_GRAB;
    member.air_entries_left = 2;
    player.state = PLAYER_STATE_IDLE;
    for (i = 0; i < 3; ++i) {
        player.probes[i] = (Vec3){0, 0, 0};
        player.attackers[i] = &enemy.task;
    }
    player.probes[slot] = (Vec3){3, 5, 9};
    player.attackers[slot] = &member.task;
    can_target = 1;
    obstacle = obstacle_checks = depth = yaw = 0;
}

void njMemCopy(void *dst, const void *src, int size)
{
    memcpy(dst, src, size);
}
float game_sqrt(float x)
{
    return sqrtf(x);
}

void aim_toward_vector(Angles *angles, Vec3 *direction, int limit)
{
    assert(limit == 0x38e && angles->y == 20);
    assert(direction->x == 2 && direction->y == 3 && direction->z == 6);
    angles->y = 0x4000;
}

int enemy_can_target_player(void)
{
    return can_target;
}

int resolve_member_grab_obstacle(Task *task)
{
    assert(task == &member.task);
    ++obstacle_checks;
    return obstacle;
}

int njPushMatrixEx(void)
{
    ++depth;
    return 1;
}
void njUnitMatrix(float matrix[4][4])
{
    assert(!matrix && depth == 1);
}
void rotate_y(int angle)
{
    yaw = angle;
}
int njPopMatrixEx(void)
{
    --depth;
    return 1;
}

void transform_point(Vec3 *in, Vec3 *out)
{
    assert(depth == 1);
    if (member.grab_slot == 0) {
        assert(in == turns && yaw == 0x10000);
        *out = *in;
    } else {
        assert(in == turns + 1 && yaw == 0xc000);
        *out = (Vec3){-in->z, in->y, in->x};
    }
}

void njAddVector(Vec3 *p, Vec3 *v)
{
    assert(depth == 0);
    p->x += v->x;
    p->y += v->y;
    p->z += v->z;
}

int main(void)
{
    int reason, slot, i;
    reset(2);
    member.animation = MEMBER_ANIM_ENTER_ACTION;
    member.weight = 0.25F;
    hold_player_grab(&member.task);
    assert(member.point.position.x == 2.5F && member.point.position.y == 4.25F);
    assert(member.point.position.z == 7.5F && member.grab_distance == 0);
    assert(member.state == MEMBER_CHECK_GRAB && member.point.rotation.y == 20 &&
           !obstacle_checks);

    /* the skater enters PLAYER_STATE_AIR during the hold. that takes one from
     * air_entries_left. the grab distance reaches exactly 200, and only a
     * distance past 200 releases the grab */
    reset(1);
    player.state = PLAYER_STATE_AIR;
    member.grab_distance = 193;
    hold_player_grab(&member.task);
    assert(member.grab_distance == 200 && member.air_entries_left == 1 &&
           member.previous_player_state == PLAYER_STATE_AIR);
    assert(member.grab_slot == 1 && member.state == MEMBER_CHECK_GRAB &&
           obstacle_checks == 1);
    assert(player.attackers[1] == &member.task && !yaw);

    reset(1);
    member.previous_player_state = player.state = PLAYER_STATE_AIR;
    hold_player_grab(&member.task);
    assert(member.air_entries_left == 2 && member.grab_distance == 7);

    for (reason = 0; reason < 6; ++reason) {
        slot = reason % 3;
        reset(slot);
        switch (reason) {
        case 0:
            member.grab_distance = 194;
            break;
        case 1:
            player.state = PLAYER_STATE_RECOVERY;
            break;
        case 2:
            can_target = 0;
            break;
        case 3:
            member.point.flags |= ENEMY_STOP_REQUEST;
            break;
        case 4:
            member.air_entries_left = 1;
            player.state = PLAYER_STATE_AIR;
            break;
        case 5:
            obstacle = 1;
            break;
        }
        hold_player_grab(&member.task);
        assert(obstacle_checks == (reason == 5) && depth == 0);
        assert(member.grab_slot == -1 &&
               member.state ==
                   (slot ? MEMBER_HIT_FORWARD : MEMBER_HIT_REVERSE));
        assert(member.point.flags == (MEMBER_RECOVERING | ENEMY_AIRBORNE |
                                      (reason == 3 ? ENEMY_STOP_REQUEST : 0)));
        assert(member.vertical_speed == 0.1F && member.saved_yaw == 0x4000);
        assert(member.next_position.x == (slot ? -3 : 4));
        assert(member.next_position.y == (slot ? 10 : 7));
        assert(member.next_position.z == (slot ? 13 : 12));
        for (i = 0; i < 3; ++i) {
            assert(player.attackers[i] == (i == slot ? 0 : &enemy.task));
        }
    }
    return 0;
}
