#include <assert.h>
#include "player/player.h"

void player_apply_position_delta(Player *);

int main(void)
{
    Player player = {0};
    Vec3 *points[] = {
        &player.position,          &player.previous_position,
        &player.contact_points[0], &player.contact_points[1],
        &player.contact_points[2], &player.previous_probe_position,
        &player.wall_plane.point,  &player.edge,
        &player.ground_plane.point};
    unsigned i;

    for (i = 0; i < sizeof(points) / sizeof(*points); ++i) {
        *points[i] = (Vec3){10 + i, 20 + i, 30 + i};
    }
    player.wall_height = 13;
    player.air_peak_y = 12;
    player.floor_height = 11;
    player.wall_plane.normal.x = 1;
    player.ground_plane.normal.y = 1;
    player.edge_direction.z = 1;
    player.position_delta = (Vec3){2, -3, 4};

    player_apply_position_delta(&player);
    for (i = 0; i < sizeof(points) / sizeof(*points); ++i) {
        assert(points[i]->x == 12 + i);
        assert(points[i]->y == 17 + i);
        assert(points[i]->z == 34 + i);
    }
    assert(player.wall_height == 10 && player.air_peak_y == 9 &&
           player.floor_height == 8);
    assert(player.wall_plane.normal.x == 1 &&
           player.ground_plane.normal.y == 1);
    assert(player.edge_direction.z == 1 && player.velocity.y == 0);
    assert(player.position_delta.x == 2 && player.position_delta.y == -3 &&
           player.position_delta.z == 4);
    return 0;
}
