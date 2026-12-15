#include "timing.h"
#include "draw/matrix.h"
#include "motion/angles.h"
#include "motion/vector.h"
#include "camera/view_commands.h"

/* approach_player_view's rates. the eye's angle about the target turns by
 * FOLLOW_ANGLE_STEP each 30 Hz frame, in 1/65536 turns. MOTION_STEP scales
 * that to a tick. the eye's distance from the target and its height each
 * close at a speed in km/h */
#define FOLLOW_ANGLE_STEP 60
#define FOLLOW_DISTANCE_KMH 5
#define FOLLOW_HEIGHT_KMH 20

void align_player_view(PlayerView *view, Player *player)
{
    Vec3 offset = player_camera_offset;

    njPushMatrixEx();
    njTranslateEx(&player->position);
    rotate_y(player->angle);
    transform_point(&offset, &view->desired_position);
    transform_point(&player_camera_target_offset, &view->desired_target);
    njPopMatrixEx();
    view->angle = game_angle(view->desired_position.x - view->desired_target.x,
                             view->desired_position.z - view->desired_target.z);
    view->fov = VIEW_CHASE_FOV;
    view->roll = approach_angle(view->roll, 0, VIEW_ROLL_STEP);
    view->mode_frame = 0;
}

/* move the desired eye toward desired, in polar terms about the desired
 * target. its angle, horizontal distance and height each close at their own
 * rate, and view->fov eases toward fov. the distance starts from
 * view->distance, which track_player_view measured */
static inline void approach_player_view(PlayerView *view, Vec3 *desired,
                                        int fov)
{
    int angle, next;
    float distance;

    angle = game_angle(view->desired_position.x - view->desired_target.x,
                       view->desired_position.z - view->desired_target.z);
    next = game_angle(desired->x - view->desired_target.x,
                      desired->z - view->desired_target.z);
    angle = approach_angle(angle, next, (int)(FOLLOW_ANGLE_STEP * MOTION_STEP));
    /* every build makes this call and drops its result */
    horizontal_distance(&view->desired_position, &view->desired_target);
    distance = approach_value(
        view->distance, horizontal_distance(desired, &view->desired_target),
        SPEED_KMH(FOLLOW_DISTANCE_KMH));
    view->desired_position.x = distance * njSin(angle) + view->desired_target.x;
    view->desired_position.y = approach_value(
        view->desired_position.y, desired->y, SPEED_KMH(FOLLOW_HEIGHT_KMH));
    view->desired_position.z = distance * njCos(angle) + view->desired_target.z;
    view->angle = game_angle(view->desired_position.x - view->desired_target.x,
                             view->desired_position.z - view->desired_target.z);
    view->fov = approach_angle(view->fov, fov, VIEW_FOV_STEP);
}

void follow_player_wall(PlayerView *view, Player *player)
{
    Vec3 offset = player_view_wall_offset;
    int fov = player_view_wall_fov;
    Vec3 desired;

    njPushMatrixEx();
    njTranslateEx(&player->position);
    rotate_x(player->angle_x);
    rotate_z(player->angle_z);
    rotate_y(player->angle);
    transform_point(&offset, &desired);
    transform_point(&player_camera_target_offset, &view->desired_target);
    njPopMatrixEx();

    approach_player_view(view, &desired, fov);
    if (player->wall_side) {
        view->roll =
            approach_angle(view->roll, ANGLE_QUARTER_TURN, VIEW_ROLL_STEP);
    } else {
        view->roll =
            approach_angle(view->roll, -ANGLE_QUARTER_TURN, VIEW_ROLL_STEP);
    }
}

void follow_player_grind(PlayerView *view, Player *player)
{
    Vec3 offset = player_view_grind_offset;
    int fov = player_view_grind_fov;
    Vec3 desired;

    njPushMatrixEx();
    njTranslateEx(&player->position);
    rotate_x(player->angle_x);
    rotate_z(player->angle_z);
    rotate_y(player->angle + player->grind_yaw_offset);
    transform_point(&offset, &desired);
    transform_point(&player_camera_target_offset, &view->desired_target);
    njPopMatrixEx();

    approach_player_view(view, &desired, fov);
    view->roll = approach_angle(view->roll, 0, VIEW_ROLL_STEP);
}

void follow_player_low(PlayerView *view, Player *player)
{
    Vec3 offset = player_view_low_offset;
    int fov = player_view_low_fov;
    Vec3 desired;

    njPushMatrixEx();
    translate(player->position.x, player->wall_height, player->position.z);
    rotate_y(player->wall_heading);
    transform_point(&offset, &desired);
    view->desired_target = player->upper_position;
    njPopMatrixEx();

    approach_player_view(view, &desired, fov);
    view->roll = approach_angle(view->roll, 0, VIEW_ROLL_STEP);
}

void follow_player_high(PlayerView *view, Player *player)
{
    Vec3 offset = player_view_high_offset;
    int fov = player_view_high_fov;
    Vec3 desired;

    njPushMatrixEx();
    njTranslateEx(&player->position);
    rotate_x(player->angle_x);
    rotate_z(player->angle_z);
    rotate_y(player->angle + player->grind_yaw_offset);
    transform_point(&offset, &desired);
    transform_point(&player_camera_target_offset, &view->desired_target);
    njPopMatrixEx();

    approach_player_view(view, &desired, fov);
    view->roll = approach_angle(view->roll, 0, VIEW_ROLL_STEP);
}
