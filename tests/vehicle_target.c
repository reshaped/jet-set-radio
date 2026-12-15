#include <assert.h>
#include "enemy/vehicle/enemy_vehicle_init.h"
#include "enemy/enemy_shared_effect.h"

int enemy_marker_requested, enemy_marker_animation_requested;
unsigned enemy_history_index = 7;
Vec3 enemy_player_history[30];
static Vehicle vehicle;
static EnemyTask enemy;
static VehicleGroup group;
static SquadActionTask controller;
static EnemyActionTiming action;
static Player player;
static SoundEffect sound;
static int beams, mode, sounds, updates, targeting;
static float effect_y;

Task *find_task(int id)
{
    assert(id == 106);
    return (Task *)&player;
}

int enemy_can_target_player(void)
{
    return targeting;
}

void update_vehicle_aim(Vehicle *v)
{
    assert(v == &vehicle && enemy_marker_requested == 1);
    ++updates;
    v->point.position.y += 3;
}

void create_enemy_beam_effect(Vec3 *p, Vec3 *target, int m, unsigned type,
                              int *result)
{
    assert(target == &enemy_player_history[7]);
    assert(type == 8 && (m != 2 || result == &vehicle.aim_blocked));
    assert(m == 2 || !result);
    ++beams;
    mode = m;
    effect_y = p->y;
}

struct SoundEffect *play_enemy_cue_sound(Task *parent, Vec3 *p, int type,
                                         int cue, int variant)
{
    assert(parent == &vehicle.task && p == &vehicle.point.position);
    assert(type == 8 && cue == 4 && variant == 1);
    ++sounds;
    return &sound;
}

static void tick(void)
{
    int n = updates;
    enemy_marker_requested = enemy_marker_animation_requested = 0;
    vehicle_action_track_target(&vehicle.task);
    assert(updates == n + 1 && enemy_marker_requested);
}

int main(void)
{
    vehicle.controller = &controller;
    controller.action = &action;
    vehicle.group = &group;
    group.enemy = &enemy;
    enemy.type = 8;
    action.warning_ticks = 5;
    action.repeat_ticks = 1;
    vehicle.delay = 7;
    vehicle.repeats = 2;
    vehicle.index = 1;
    vehicle.point.position.y = 10;
    vehicle.point.flags = 0x80040002;
    targeting = 1;
    tick();
    assert(!beams && vehicle.delay == 6);
    tick();
    assert(beams == 1 && mode == 2 && effect_y == 23);
    assert(vehicle.point.flags == 0xe0040002);
    tick();
    assert(enemy_marker_animation_requested && beams == 1);
    player.state = 1;
    player.boost_timer = 1;
    tick();
    assert(!enemy_marker_animation_requested &&
           vehicle.point.flags == 0xc0040002);
    vehicle.point.flags |= 0x20000000;
    targeting = 0;
    tick();
    assert(!(vehicle.point.flags & 0x20000000));
    targeting = 1;
    player.state = 0;
    vehicle.aim_blocked = 1;
    vehicle.point.flags |= 0x20000000;
    tick();
    assert(!(vehicle.point.flags & 0x20000000));
    vehicle.point.flags |= 0x20000000;
    tick();
    assert(beams == 2 && mode == 0 && vehicle.index == 0 && effect_y == 38);
    assert(vehicle.repeats == 1 && vehicle.delay == 1 && vehicle.state == 2);
    assert(sounds == 1 && vehicle.sound == &sound);
    tick();
    assert(beams == 3 && mode == 1 && effect_y == 41 && sounds == 1);
    assert(!vehicle.point.flags && !vehicle.repeats && !vehicle.delay &&
           vehicle.action == 5);
    tick();
    assert(beams == 3 && sounds == 1);
    return 0;
}
