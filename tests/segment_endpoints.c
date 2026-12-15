#include <assert.h>
#include "player/player.h"
#include "enemy/squad/enemy_member.h"

void register_player_water_probe(Player *player);

static Player player;
static EnemyMember member;
static Segment water, action;
static Vec3 offsets[2] = {{4, 6, 8}, {-5, 2, 1}};
static Vec3 *expected;
static int transforms, probes;
static Hit contact;

void transform_point(Vec3 *in, Vec3 *out)
{
    assert(in == expected && out == &member.next_position);
    out->x = in->x + 10;
    out->y = in->y - 2;
    out->z = in->z + 1;
    ++transforms;
}

void register_segment(Segment *segment, Vec3 *start, Vec3 *end, Hit **hits,
                      int id, int mask)
{
    if (segment == &water) {
        assert(hits == &player.water_hits && id == 106 && mask == 8);
        assert(start->x == 3 && start->y == 2.0F + 5.1F && start->z == -4);
        assert(end->x == 3 && end->y == 0 && end->z == -4);
    } else {
        assert(segment == &action && id == 77 && mask == 99 &&
               hits == &member.hits);
        assert(start->x == -2 && start->y == 9 && start->z == 6);
        assert(end->x == expected->x + 10 && end->y == expected->y - 3);
        assert(end->z == expected->z + 1);
    }
    ++probes;
    *hits = &contact;
}

static void check_action(int id, Vec3 *offset)
{
    probes = transforms = 0;
    expected = offset;
    member.grab_slot = id;
    member.next_position = (Vec3){-2, 4, 6};
    member.hits = 0;
    register_member_action_segment(&member.task);
    assert(probes == 1 && transforms == 1 && member.hits == &contact);
    assert(member.next_position.y == expected->y - 2);
}

int main(void)
{
    player.water_probe = &water;
    player.task.id = 106;
    player.position = (Vec3){3, 2, -4};
    register_player_water_probe(&player);
    assert(probes == 1 && player.water_hits == &contact &&
           player.position.y == 2);
    member.task.id = 77;
    member.segment = &action;
    member.action_offsets = offsets;
    check_action(0, &offsets[0]);
    check_action(1, &offsets[1]);
    check_action(-1, &offsets[1]);
    return 0;
}
