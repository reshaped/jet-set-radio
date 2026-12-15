#include <assert.h>
#include "enemy/patrol_car/patrol_car.h"
#include "enemy/police_bike/police_bike.h"
#include "enemy/sedan/sedan.h"
#include "collision/body_model.h"

void register_vehicle_patrol_car(PatrolCar *);
void register_vehicle_police_bike(PoliceBike *);
void register_vehicle_sedan(Sedan *);
void register_rear_contacts_patrol_car(PatrolCar *);
void register_rear_contacts_sedan(Sedan *);

#define PATROL_CAR_ID 20
#define POLICE_BIKE_ID 22
#define SEDAN_ID 26

Vec3 patrol_car_rear_offsets[] = {{-4, 2, 10}, {4, -2, 10}};
Vec3 sedan_rear_offsets[] = {{-3, 6, 12}, {3, -6, 12}};
Vec3 police_bike_rear_offset = {1, 2, 3};

static CollisionBody body;
static CollisionGroup group;
static Segment probes[2];
static Motion motion;
static Hit marker;
static int vehicle_id, bodies, groups, transforms, segments;
static Vec3 *expected_rear, starts[2], ends[2];

void register_body_motion(CollisionBody *b, Motion *m, float frame, Hit **hits,
                          int id, Vec3 *points)
{
    assert(id == vehicle_id && b == &body && m == &motion);
    assert(frame == (vehicle_id == POLICE_BIKE_ID ? 4.5F : 0) &&
           points == expected_rear);
    *hits = &marker;
    ++bodies;
}

void register_collision_motion(CollisionGroup *g, Motion *m, float frame,
                               Hit **hits, int id, Vec3 *points)
{
    assert(id == vehicle_id && g == &group && m == &motion && !points);
    assert(frame == (vehicle_id == POLICE_BIKE_ID ? 4.5F : 0));
    *hits = &marker;
    ++groups;
}

void transform_point(Vec3 *src, Vec3 *out)
{
    assert(vehicle_id == POLICE_BIKE_ID && src == &police_bike_rear_offset);
    *out = (Vec3){src->x + 10, src->y + 20, src->z + 30};
    ++transforms;
}

void transform_points(Vec3 *src, Vec3 *out, unsigned count)
{
    unsigned i;
    assert(count == 2 &&
           src == (vehicle_id == PATROL_CAR_ID ? patrol_car_rear_offsets
                                               : sedan_rear_offsets));
    for (i = 0; i < count; ++i) {
        out[i] = (Vec3){src[i].x + 10, src[i].y + 20, src[i].z + 30};
    }
    ++transforms;
}

void register_segment(Segment *segment, Vec3 *start, Vec3 *end, Hit **hits,
                      int id, int mask)
{
    assert(id == vehicle_id && mask == 3 && segments < 2);
    assert(segment == &probes[segments]);
    starts[segments] = *start;
    ends[segments] = *end;
    *hits = &marker;
    ++segments;
}

static void check_probe(int i, float x, float z, float top, float bottom)
{
    assert(i < segments);
    assert(starts[i].x == x && starts[i].y == top && starts[i].z == z);
    assert(ends[i].x == x && ends[i].y == bottom && ends[i].z == z);
}

static void expect(int body_count, int group_count, int transform_count,
                   int segment_count)
{
    assert(bodies == body_count && groups == group_count);
    assert(transforms == transform_count && segments == segment_count);
    bodies = groups = transforms = segments = 0;
}

static void check_two_probes(void)
{
    EnemyTask enemy = {.flags = 1, .position = {0, 15, 0}};
    VehicleDriver driver = {.enemy = &enemy};
    PatrolCar v = {.task.id = PATROL_CAR_ID,
                   .driver = &driver,
                   .baked = &motion,
                   .body = &body,
                   .group = &group,
                   .rear = {{1, 2, 3}, {4, 5, 6}}};

    vehicle_id = PATROL_CAR_ID;
    expected_rear = v.rear;
    v.contacts[1].segment = &probes[0];
    v.contacts[2].segment = &probes[1];
    register_vehicle_patrol_car(&v);
    register_rear_contacts_patrol_car(&v);
    expect(0, 0, 0, 0);
    assert(v.height[0] == 15 && v.height[1] == 15 && v.rear[0].y == 15 &&
           v.rear[1].y == 15);

    enemy.flags = 0;
    v.contacts[1].hits = v.contacts[2].hits = &marker;
    register_vehicle_patrol_car(&v);
    expect(1, 0, 0, 0);
    assert(v.hits == &marker && !v.contacts[1].hits && !v.contacts[2].hits);

    /* with the enemy at rest, a moving rear point is enough to register
     * both probes */
    v.rear_speed[1] = 1;
    v.height[0] = 20;
    v.height[1] = 12;
    register_vehicle_patrol_car(&v);
    check_probe(0, 1, 3, 25, 19);
    check_probe(1, 4, 6, 20, 11);
    expect(1, 0, 0, 2);
    assert(v.contacts[1].hits == &marker && v.contacts[2].hits == &marker);

    v.state = 3;
    register_vehicle_patrol_car(&v);
    expect(1, 0, 0, 0);
    assert(!v.contacts[1].hits && !v.contacts[2].hits);

    /* in states CAR_BRAKE to CAR_TURNED_B, the heights come from the
     * transformed offsets. the rear points stay where they were */
    v.state = CAR_BRAKE;
    register_vehicle_patrol_car(&v);
    expect(1, 0, 1, 0);
    assert(v.height[0] == 22 && v.height[1] == 18);
    assert(v.rear[0].y == 15 && v.rear[1].y == 15);

    enemy.flags = 0x80000;
    v.height[0] = 31;
    register_vehicle_patrol_car(&v);
    check_probe(0, 6, 40, 27, 30);
    check_probe(1, 14, 40, 23, 17);
    expect(0, 1, 1, 2);
    assert(!v.hits && v.group_hits == &marker && v.rear[0].y == 22);
}

static void check_single_probe(void)
{
    EnemyTask enemy = {.flags = 1, .position = {7, 10, 8}};
    VehicleDriver driver = {.enemy = &enemy};
    PoliceBike v = {.task.id = POLICE_BIKE_ID,
                    .driver = &driver,
                    .motion = &motion,
                    .frame = 4.5F,
                    .body = &body,
                    .group = &group};

    vehicle_id = POLICE_BIKE_ID;
    expected_rear = 0;
    v.contacts[1].segment = &probes[0];
    register_vehicle_police_bike(&v);
    expect(0, 0, 0, 0);
    assert(v.height == 10 && v.rear.y == 10);

    enemy.flags = 0;
    v.contacts[1].hits = &marker;
    register_vehicle_police_bike(&v);
    expect(1, 0, 0, 0);
    assert(v.hits == &marker && !v.contacts[1].hits);

    enemy.vertical_speed = -1;
    v.height = 15;
    v.state = 1;
    register_vehicle_police_bike(&v);
    check_probe(0, 7, 8, 20, 14);
    expect(1, 0, 0, 1);
    assert(v.contacts[1].hits == &marker);

    enemy.flags = 0x80000;
    v.state = 7;
    register_vehicle_police_bike(&v);
    check_probe(0, 11, 33, 27, 14);
    expect(0, 1, 1, 1);
    assert(!v.hits && v.group_hits == &marker && v.rear.y == 22);
}

static void check_group_contacts(void)
{
    EnemyTask enemy = {.flags = 0x280000, .speed = 1};
    VehicleDriver driver = {.enemy = &enemy};
    Sedan v = {.task.id = SEDAN_ID,
               .driver = &driver,
               .baked = &motion,
               .body = &body,
               .group = &group,
               .state = CAR_TURNED_B};

    vehicle_id = SEDAN_ID;
    expected_rear = v.rear;
    v.contacts[1].segment = &probes[0];
    v.contacts[2].segment = &probes[1];
    register_vehicle_sedan(&v);
    expect(0, 1, 1, 0);
    assert(v.height[0] == 26 && v.height[1] == 14 && v.rear[0].y == 0);
    v.state = CAR_FINISH_TURN_A;
    register_vehicle_sedan(&v);
    check_probe(0, 0, 0, 31, 25);
    check_probe(1, 0, 0, 19, 13);
    expect(0, 1, 0, 2);

    enemy.flags = 0;
    register_vehicle_sedan(&v);
    expect(1, 0, 0, 2);
    assert(v.hits == &marker);
    enemy.flags = 0x80000;
    register_vehicle_sedan(&v);
    check_probe(0, 7, 42, 31, 25);
    check_probe(1, 13, 42, 19, 13);
    expect(0, 1, 1, 2);
    assert(!v.hits && v.group_hits == &marker);
    enemy.flags = 1;
    register_rear_contacts_sedan(&v);
    expect(0, 0, 0, 0);
}

int main(void)
{
    check_two_probes();
    check_single_probe();
    check_group_contacts();
    return 0;
}
