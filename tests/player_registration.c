#include <assert.h>
#include <string.h>
#include "player/player_contact_motion.h"
#include "collision/model.h"
#include "stages/stage_targets.h"
#include "motion/angles.h"

static Player p;
static HitStats stats;
static PlayerBounds bounds = {{1, 2, 3},  {-2, -3, -4}, {0, 8, 1}, {1, 4, -1},
                              {2, -2, 2}, 0x81,         0x36};
static Vec3 saved[3] = {{13, 7, -1}, {-8, 19, 2}, {1, 9, 0}};
static Segment lines[9];
static int line_registered[9];
static Capsule sweeps[3];
static Hit hit;
static int line_count, sweep_count, updates;
static Vec3 origins[3];
static int depth;
static char rotations[8];
static int turn_count;

static void equal(Vec3 actual, Vec3 expected)
{
    assert(actual.x == expected.x && actual.y == expected.y &&
           actual.z == expected.z);
}

static Vec3 add(Vec3 a, Vec3 b)
{
    return (Vec3){a.x + b.x, a.y + b.y, a.z + b.z};
}

/* the matrix stubs keep only a translation. a transformed point is the current
 * origin plus its offset. turn records each rotation's axis in order and checks
 * its angle */
int njPushMatrixEx(void)
{
    assert(depth < 2);
    origins[depth + 1] = origins[depth];
    ++depth;
    return 1;
}

int njPopMatrixEx(void)
{
    assert(depth > 0);
    --depth;
    return 1;
}

void translate(float x, float y, float z)
{
    assert(depth == 1);
    origins[depth] = add(origins[depth], (Vec3){x, y, z});
}

static void turn(char axis, int angle)
{
    int expected = 0;
    if (turn_count == 5 && line_count == 3 && axis == 'y') {
        expected = p.angle;
    }
    if (turn_count == 6 && line_count == 3 && axis == 'x') {
        expected = 0x2000;
    }
    assert(depth && turn_count < 7 && angle == expected);
    rotations[turn_count++] = axis;
}

void rotate_x(int angle)
{
    turn('x', angle);
}
void rotate_y(int angle)
{
    turn('y', angle);
}
void rotate_z(int angle)
{
    turn('z', angle);
}
void njUnitRotPortion(float (*matrix)[16])
{
    assert(!matrix);
    turn('i', 0);
}

void transform_vector(Vec3 *in, Vec3 *out)
{
    assert(depth == 2 && in == out);
    equal(*in, (Vec3){0, 0, -p.impulse_speed});
}

void transform_player_point(Vec3 *out, float x, float y, float z)
{
    assert(depth == 1);
    *out = add(origins[depth], (Vec3){x, y, z});
}

void set_player_velocity(Player *player, float x, float y, float z)
{
    assert(player == &p && !x && z == p.speed);
    player->velocity = (Vec3){x, y, z};
}

void player_update_ground(Player *player)
{
    assert(player == &p && !depth && !line_count && !updates);
    ++updates;
}

void register_segment(Segment *s, Vec3 *a, Vec3 *b, Hit **hits, int id,
                      int mask)
{
    Hit **owners[] = {&p.sweep_hits,
                      &p.extension_hits,
                      &p.edge_hits,
                      &p.offset_hits[0],
                      &p.offset_hits[1],
                      &p.offset_hits[2],
                      &p.ground_probe_hits[0],
                      &p.ground_probe_hits[1],
                      &p.ground_probe_hits[2]};
    unsigned i;
    for (i = 0; i < sizeof(lines) / sizeof(lines[0]); ++i) {
        if (s == &lines[i]) {
            break;
        }
    }
    assert(i < sizeof(lines) / sizeof(lines[0]));
    assert(depth == 1 && id == TASK_PLAYER && hits == owners[i]);
    assert(!line_registered[i]);
    line_registered[i] = 1;
    s->start = *a;
    s->end = *b;
    s->mask = mask;
    *hits = &hit;
    ++line_count;
}

void register_capsule(Capsule *c, Vec3 *direction, Vec3 *first, Vec3 *second,
                      float radius, Hit **hits, int id, int mask)
{
    int i = sweep_count++;
    assert(depth == 1 && i < 3 && c == &sweeps[i]);
    assert(first == &p.contact_points[i] && direction == first);
    assert(hits == &p.secondary_hits[i == 2] && id == TASK_PLAYER &&
           mask == 0x36);
    c->first = *first;
    c->second = *second;
    c->radius = radius;
    *hits = &hit;
}

static void reset(void)
{
    int i;

    memset(&p, 0, sizeof(p));
    memset(lines, 0, sizeof(lines));
    memset(line_registered, 0, sizeof(line_registered));
    memset(rotations, 0, sizeof(rotations));
    turn_count = line_count = sweep_count = updates = 0;
    p.task.id = TASK_PLAYER;
    p.stats = &stats;
    stats.contact_radius = 2.25F;
    stats.wall_radius = 3.75F;
    p.position = (Vec3){10, 20, 30};
    p.push = (Vec3){3, -4, 6};
    p.collision_offset = (Vec3){3, 5, 7};
    p.probe_delta = (Vec3){1, -2, 2};
    p.speed = 4;
    p.vertical_speed = -3;
    p.angle = p.wall_heading = -ANGLE_HALF_TURN;
    p.previous_probe_position = (Vec3){-7, 3, 21};
    p.sweep_probe = &lines[0];
    p.extension_probe = &lines[1];
    p.edge_probe = &lines[2];
    p.edge_hits = &hit;
    for (i = 0; i < 3; ++i) {
        p.offset_probes[i] = &lines[i + 3];
        p.ground_probes[i] = &lines[i + 6];
        p.offset_hits[i] = &hit;
        p.capsules[i] = &sweeps[i];
        p.contact_points[i] = saved[i];
    }
}

static void check_sweeps(Vec3 end, int wall, int rebase)
{
    Vec3 points[] = {bounds.upper, bounds.lower, bounds.extent};
    int i;

    assert(!depth && sweep_count == 3);
    assert(p.secondary_hits[0] == &hit && p.secondary_hits[1] == &hit);
    equal(p.air_position, end);
    for (i = 0; i < 3; ++i) {
        Vec3 next = add(end, points[i]);
        Vec3 previous = next;
        previous.z -= p.speed;
        equal(sweeps[i].first, rebase ? previous : saved[i]);
        equal(sweeps[i].second, next);
        equal(p.contact_points[i], next);
        assert(sweeps[i].radius ==
               (wall && i < 2 ? stats.wall_radius : stats.contact_radius));
    }
}

static void ground(float speed, int tag, unsigned mask, float impulse,
                   float decay, float remaining)
{
    PlayerBounds frame = bounds;
    Vec3 end = {14, 23, 39 - impulse + speed};
    int i;

    reset();
    frame.mask = mask;
    p.speed = speed;
    p.primary_tag = tag;
    p.impulse_speed = impulse;
    p.impulse_decay = decay;
    if (tag == 12) {
        for (i = 0; i < 3; ++i) {
            p.offset_hits[i] = NULL;
        }
    }
    register_player_ground(&p, &frame);
    check_sweeps(end, 0, 0);
    assert(!strcmp(rotations, "yxzy") && !p.edge_hits);
    assert(p.impulse_speed == remaining);
    assert(p.sweep_hits == &hit && p.extension_hits == &hit);
    assert(lines[0].mask == mask && lines[1].mask == mask);
    equal(p.previous_probe_position, p.contact_points[2]);
    equal(lines[0].start, (Vec3){15, 25, 42 - impulse});
    equal(lines[0].end, add(end, bounds.first));
    equal(lines[1].start, lines[0].end);
    equal(lines[1].end, add(end, bounds.second));
    assert(line_count == (tag == 12 ? 5 : 2));
    for (i = 0; i < 3; ++i) {
        if (tag == 12) {
            Vec3 offset = player_probe_offsets[speed < 0][i];
            assert(p.offset_hits[i] == &hit);
            equal(p.probe_offsets[i], offset);
            equal(lines[i + 3].start, add(lines[1].start, offset));
            equal(lines[i + 3].end, add(lines[1].end, offset));
            assert(lines[i + 3].mask == mask);
        } else {
            assert(!p.offset_hits[i]);
        }
    }
}

static void airborne(int alternate, int ended, unsigned mask, float speed)
{
    PlayerBounds frame = bounds;
    Vec3 end = {14, 11, 38 + speed};
    unsigned expected_mask = ended ? mask : mask | PROBE_RAIL;

    reset();
    frame.mask = mask;
    p.speed = speed;
    if (alternate) {
        p.edge_hits = NULL;
    }
    p.grind_ended = ended;
    if (alternate) {
        register_player_surface_jump(&p, &frame);
    } else {
        register_player_air(&p, &frame, 0);
    }
    check_sweeps(end, 0, 0);
    assert(!strcmp(rotations, alternate ? "yixz" : "yx"));
    assert(line_count == 2 + alternate);
    equal(p.velocity, (Vec3){0, -3, speed});
    assert(lines[0].mask == expected_mask && lines[1].mask == expected_mask);
    equal(lines[0].start, (Vec3){-7, 3, 21});
    equal(lines[0].end, add(end, bounds.first));
    equal(p.previous_probe_position, lines[0].end);
    equal(lines[1].start, p.previous_probe_position);
    equal(lines[1].end, end);
    if (alternate) {
        assert(lines[2].mask == 16 && p.edge_hits == &hit);
        equal(lines[2].start, (Vec3){end.x, 10000, end.z});
        equal(lines[2].end, (Vec3){end.x, -10000, end.z});
    } else {
        assert(!p.edge_hits);
    }
}

static void grind(int rebase)
{
    Vec3 end = {14, 23, 43};
    reset();
    register_player_grind(&p, &bounds, rebase);
    check_sweeps(end, 0, rebase);
    assert(!strcmp(rotations, "xzy") && line_count == 2 && !p.edge_hits);
    equal(lines[0].start, (Vec3){15, 25, 42});
    equal(lines[0].end, add(end, bounds.first));
    equal(lines[1].start, lines[0].end);
    equal(lines[1].end, add(end, bounds.second));
    equal(p.previous_probe_position, p.contact_points[2]);
}

static void wall(void)
{
    Vec3 end = {14, 20, 43};
    reset();
    register_player_wall(&p, &bounds);
    check_sweeps(end, 1, 0);
    assert(!strcmp(rotations, "yx") && line_count == 1 && !p.edge_hits);
    equal(p.velocity, (Vec3){0, 0, 4});
    equal(lines[0].start, add(end, bounds.first));
    equal(lines[0].end, add(end, bounds.second));
    equal(p.previous_probe_position, p.contact_points[2]);
}

static void ground_probes(void)
{
    Vec3 feet[] = {{16.5F, 21, 40.5F}, {11.5F, 21, 40.5F}, {14, 21, 51}};
    int i;
    reset();
    player_update_recovery_ground(&p);
    assert(updates == 1 && !depth && !strcmp(rotations, "xzy"));
    assert(line_count == 3 && !sweep_count);
    for (i = 0; i < 3; ++i) {
        assert(lines[i + 6].mask == PROBE_RECOVERY_FLOOR);
        equal(p.ground_points[i], feet[i]);
        equal(lines[i + 6].end, feet[i]);
        feet[i].y += 5;
        equal(lines[i + 6].start, feet[i]);
    }
}

static CollisionGroup group;
static int scaled, registered, queried;

float vector_distance(Vec3 *a, Vec3 *b)
{
    assert(!depth && line_count == 3);
    assert(a == &p.position && b == &p.effect_position);
    assert(a->y == b->y && a->z == b->z && b->x >= a->x);
    return b->x - a->x;
}

void scale_y(float value)
{
    assert(depth == 1 && !scaled && turn_count == 6);
    assert(value == (p.effect_position.x > 15 ? 5 : p.effect_position.x - 10));
    scaled = 1;
}

void register_collision_motion(CollisionGroup *shape, Motion *motion,
                               float frame, Hit **hits, int id, Vec3 *points)
{
    assert(!registered && depth == 1 && updates == 1 && line_count == 3);
    assert(shape == &group && !motion && !frame && !points);
    assert(hits == &p.hits && id == p.task.id);
    assert(!strcmp(rotations, scaled ? "xzyxzy" : "xzyxzyx"));
    equal(origins[1],
          add(scaled ? p.position : p.effect_position, p.collision_offset));
    *hits = &hit;
    registered = 1;
}

void query_incomplete_target(Vec3 *point, TargetState **out)
{
    assert(!queried && registered && !depth && !p.can_spray);
    assert(point == &p.position && out == &p.target);
    queried = 1;
}

static void hit_motion(int recover, float distance)
{
    reset();
    scaled = registered = queried = 0;
    p.collision_group = &group;
    p.effect_position = p.position;
    p.effect_position.x += distance;
    p.fade = 0.25F;
    p.can_spray = 1;
    if (recover) {
        update_player_scaled_collision(&p);
    } else {
        update_player_tilted_collision(&p);
    }
    assert(queried && scaled == recover && p.hits == &hit);
}

int main(void)
{
    unsigned mask;
    int ended, speed;

    for (mask = 0; mask <= 0xff; ++mask) {
        for (speed = -4; speed <= 4; speed += 4) {
            ground(speed, 10, mask, 2, 0.5F, 1.5F);
            ground(speed, 12, mask, 2, 0.5F, 1.5F);
            ground(speed, 12, mask, 2, 3, 0);
            ground(speed, 12, mask, 0, -1, 0);
            ground(speed, 12, mask, -1, -2, 0);
        }
        for (ended = 0; ended <= 1; ++ended) {
            for (speed = -4; speed <= 4; speed += 4) {
                airborne(0, ended, mask, speed);
                airborne(1, ended, mask, speed);
            }
        }
    }
    grind(0);
    grind(1);
    wall();
    ground_probes();
    hit_motion(0, 3);
    hit_motion(1, 0);
    hit_motion(1, 3);
    hit_motion(1, 5);
    hit_motion(1, 8);
    return 0;
}
