#include <assert.h>
#include "player/player_spawn.h"

static void check_spawn(int set_angles)
{
    PlayerSpawn spawn = {0};
    Player player = {0};
    int i;

    spawn.position = (Vec3){-5, 12, 37};
    spawn.rotation = (Angles){100, -200, 300};
    spawn.speed = 2.5F;
    player.body_angles = (Angles){1, 2, 3};
    player.ground_plane.point.x = player.ground_plane.normal.z = 1;
    player.vertical_speed = player.gravity = player.rise_gravity = -2;
    player.velocity = player.push = player.collision_offset =
        (Vec3){-1, -2, -3};
    player.grind_group = player.grind_stance = 3;
    player.impulse_angle = player.impulse_speed = player.impulse_decay = 4;
    player.contact_brake_latched = 93;
    player.duration = 44;
    for (i = 0; i < STICK_HISTORY; ++i) {
        player.stick_angles[i] = i + 1;
        player.stick_lengths[i] = 10 - i;
    }

    player_reset_spawn(&player, &spawn, set_angles);
    assert(player.reset_view && player.speed == 2.5F);
    assert(player.position.x == -5 && player.position.y == 12 &&
           player.position.z == 37);
    assert(player.wall_height == 12 && player.air_peak_y == 12);
    for (i = 0; i < 3; ++i) {
        Vec3 point = player.contact_points[i];
        assert(point.x == -5 && point.y == 26 && point.z == 37);
    }
    assert(player.angle_x == 100 && player.angle == -200 &&
           player.angle_z == 300);
    assert(player.body_angles.x == (set_angles ? 100 : 1));
    assert(player.body_angles.y == (set_angles ? -200 : 2));
    assert(player.body_angles.z == (set_angles ? 300 : 3));
    assert(!player.vertical_speed && !player.gravity && !player.rise_gravity);
    assert(!player.velocity.x && !player.velocity.y && !player.velocity.z);
    assert(!player.grind_group && !player.grind_stance);
    assert(!player.impulse_angle && !player.impulse_speed &&
           !player.impulse_decay);
    assert(!player.ground_plane.point.x && !player.ground_plane.normal.z);
    assert(!player.push.y && !player.collision_offset.z);
    assert(!player.duration && player.random_seed == 1 &&
           player.contact_brake_latched == 93);
    for (i = 0; i < STICK_HISTORY; ++i) {
        assert(!player.stick_angles[i] && !player.stick_lengths[i]);
    }
}

int main(void)
{
    player_reset_spawn(0, 0, 1);
    check_spawn(0);
    check_spawn(1);
    return 0;
}
