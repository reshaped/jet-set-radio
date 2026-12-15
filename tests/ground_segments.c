#include <assert.h>
#include "enemy/guard/enemy_guard.h"
#include "enemy/pedestrians/npc_route.h"

static SquadTask squad;
static EnemyTask enemy;
static RouteNpc npc;
static Segment segment;
static Hit contact;
static int queries;

/* each probe passes copies of its points. the start is 3 higher and the end
 * 1 lower */
void register_segment(Segment *query, Vec3 *start, Vec3 *end, Hit **hits,
                      int id, int mask)
{
    assert(query == &segment && mask == 99);
    if (id == 42) {
        assert(hits == &squad.hits);
        assert(start != &enemy.position && end != &squad.next_position);
    } else {
        assert(id == 43 && hits == &npc.hits);
        assert(start != &npc.position && end != &npc.next);
    }
    assert(start->x == 1 && start->y == 5 && start->z == 3);
    assert(end->x == 4 && end->y == 4 && end->z == 6);
    *hits = &contact;
    ++queries;
}

static void check_formation(void (*move)(Task *), float speed,
                            float vertical_speed)
{
    queries = 0;
    enemy.speed = speed;
    enemy.vertical_speed = vertical_speed;
    squad.hits = speed || vertical_speed ? 0 : &contact;
    move(&squad.task);
    assert(enemy.position.y == 2 && squad.next_position.y == 5);
    if (speed || vertical_speed) {
        assert(queries == 1 && squad.hits == &contact);
    } else {
        assert(queries == 0 && squad.hits == 0);
    }
}

static void check(float speed, float vertical_speed)
{
    unsigned flags;
    check_formation(register_squad_ground_segment, speed, vertical_speed);
    check_formation(register_guard_ground_segment, speed, vertical_speed);
    for (flags = 0; flags < 4; ++flags) {
        int active = (speed || vertical_speed) && !(flags & 1);
        queries = 0;
        npc.speed = speed;
        npc.vertical_speed = vertical_speed;
        npc.flags = flags;
        npc.hits = active ? 0 : &contact;
        probe_npc_ground(&npc.task);
        assert(npc.position.y == 2 && npc.next.y == 5);
        assert(queries == active && npc.hits == (active ? &contact : 0));
    }
}

int main(void)
{
    squad.task.id = 42;
    npc.task.id = 43;
    squad.segment = npc.segment = &segment;
    squad.enemy = &enemy;
    enemy.position = npc.position = (Vec3){1, 2, 3};
    squad.next_position = npc.next = (Vec3){4, 5, 6};
    /* only a nonzero speed or vertical speed probes. -0.0 counts as zero */
    check(0.0F, 0.0F);
    check(-0.0F, 0.0F);
    check(4.0F, 0.0F);
    check(0.0F, -1.5F);
    check(-0.5F, 0.5F);
    return 0;
}
