#include <assert.h>
#include "enemy/squad/squad_member.h"
#include "enemy/tank/group.h"
#include "enemy/helicopter/helicopter.h"

void probe_helicopter_ground(Helicopter *v);
void probe_helicopter_landing(Helicopter *v);
void probe_helicopter_ahead(Helicopter *v);

static Segment line;
static Hit current, stale;
static Hit **output;
static Vec3 from, to;
static int calls, owner_id, collision_mask;

void register_segment(Segment *segment, Vec3 *start, Vec3 *end, Hit **hits,
                      int id, int mask)
{
    assert(segment == &line && hits == output);
    from = *start;
    to = *end;
    owner_id = id;
    collision_mask = mask;
    *hits = &current;
    ++calls;
}

static void check(int count, int id, int mask, float start_y, Vec3 target)
{
    assert(calls == count && owner_id == id && collision_mask == mask);
    assert(from.x == 11 && from.y == start_y && from.z == -3);
    assert(to.x == target.x && to.y == target.y && to.z == target.z);
    assert(*output == &current);
}

int main(void)
{
    EnemyTask owner = {0};
    SquadGroup squad = {0};
    TankGroup group = {0};
    Helicopter vehicle = {0};
    Vec3 target = {7, 20, -12};

    owner.position = (Vec3){11, 4, -3};
    squad.owner = &owner;
    squad.ground = target;
    squad.segment = &line;
    squad.task.id = 18;
    squad.hits = &stale;
    output = &squad.hits;
    check_squad_ground(&squad.task);
    assert(!calls && !squad.hits);
    owner.speed = -1;
    check_squad_ground(&squad.task);
    check(1, 18, 99, 4, target);

    group.owner = &owner;
    group.position = target;
    group.segment = &line;
    group.task.id = 42;
    group.hits = &stale;
    output = &group.hits;
    /* ENEMY_WAIT_PATH skips the probe and keeps the last hits */
    owner.flags = ENEMY_WAIT_PATH;
    check_tank_ground(&group.task);
    assert(calls == 1 && group.hits == &stale);
    owner.flags = 0;
    owner.speed = 0;
    check_tank_ground(&group.task);
    assert(calls == 1 && !group.hits);
    owner.vertical_speed = 2;
    check_tank_ground(&group.task);
    check(2, 42, 3, 9, (Vec3){7, 18, -12});
    owner.vertical_speed = 0;
    owner.speed = 2;
    check_tank_ground(&group.task);
    check(3, 42, 3, 9, (Vec3){7, 18, -12});
    assert(group.position.y == 20);

    vehicle.enemy = &owner;
    vehicle.next_position = target;
    vehicle.velocity = (Vec3){-2, 10, 0.5F};
    vehicle.segment = &line;
    vehicle.task.id = 73;
    vehicle.hits = &stale;
    output = &vehicle.hits;
    owner.speed = 0;
    probe_helicopter_ground(&vehicle);
    assert(calls == 3 && vehicle.hits == &stale);
    probe_helicopter_landing(&vehicle);
    check(4, 73, 1, 4, target);
    probe_helicopter_ahead(&vehicle);
    check(5, 73, 3, 9, (Vec3){-83, 19, 10.5F});
    owner.speed = 1;
    probe_helicopter_ground(&vehicle);
    check(6, 73, 3, 9, (Vec3){7, 19, -12});
    assert(owner.position.y == 4 && vehicle.next_position.y == 20);
    return 0;
}
