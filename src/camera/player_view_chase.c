/* the chase eye keeps CHASE_NEAR to CHASE_REACH units from the skater,
 * measured horizontally. its aim is CHASE_REACH from the eye on the line
 * through the skater. a closer eye therefore aims past the skater */
#include "draw/matrix.h"
#include "motion/angles.h"
#include "motion/vector.h"
#include "camera/view_commands.h"

#pragma opt_common_subs off

/* turn offset by the skater's pitch and roll. point is the turned offset
 * from the skater's x and z at height y. chase_player_view reads only
 * point.y */
static inline void tilt_offset(const Player *player, float y, Vec3 *offset,
                               Vec3 *point)
{
    njPushMatrixEx();
    translate(player->position.x, y, player->position.z);
    rotate_x(player->angle_x);
    rotate_z(player->angle_z);
    transform_point(offset, point);
    njPopMatrixEx();
}

#define CHASE_NEAR 30
#define CHASE_REACH 43
#define CHASE_HEIGHT 18

static inline float project_axis(float origin, float direction, float distance)
{
    return direction * distance + origin;
}

void chase_player_view(PlayerView *view, Player *player)
{
    Vec3 direction, offset, point;
    float x, z, tx, tz;
    float y = player->wall_height > player->position.y ? player->position.y
                                                       : player->wall_height;
    float distance =
        horizontal_distance(&view->desired_position, &player->position);
    float height, zero, dx, dz;

    if (distance > CHASE_REACH) {
        distance = CHASE_REACH;
    }
    if (distance < CHASE_NEAR) {
        distance = CHASE_NEAR;
    }

    direction.x = view->desired_position.x - player->position.x;
    direction.y = 0;
    direction.z = view->desired_position.z - player->position.z;
    njUnitVector(&direction);

    x = project_axis(player->position.x, dx = direction.x, distance);
    z = project_axis(player->position.z, dz = direction.z, distance);
    tx = x - dx * CHASE_REACH;
    tz = z - dz * CHASE_REACH;
    view->angle = game_angle(x - tx, z - tz);

    offset.x = zero = 0;
    offset.y = CHASE_HEIGHT;
    offset.z = zero;
    tilt_offset(player, y, &offset, &point);
    view->desired_position.x = x;
    view->desired_position.y = point.y;
    view->desired_position.z = z;
    view->desired_position.y += view->height_offset;

    height = player->position.y - (player->wall_height + VIEW_TARGET_HEIGHT);
    if (height > 0) {
        offset.y = height + VIEW_TARGET_HEIGHT;
    } else {
        offset.y = VIEW_TARGET_HEIGHT;
    }
    offset.x = 0;
    offset.z = 0;
    tilt_offset(player, y, &offset, &point);
    view->desired_target.x = tx;
    view->desired_target.y = point.y;
    view->desired_target.z = tz;
    view->fov = VIEW_CHASE_FOV;
    view->roll = approach_angle(view->roll, 0, VIEW_ROLL_STEP);
}
