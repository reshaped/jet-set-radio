#include "timing.h"
#include "player/player_pose.h"
#include "motion/angles.h"
#include "motion/math.h"
#include "camera/view_commands.h"

/* a target below SPRAY_LOW_HEIGHT or above SPRAY_HIGH_HEIGHT, in the skater's
 * frame, takes a low or high clip. a back clip takes its place for a target
 * more than a quarter turn around. that target must also lie more than
 * SPRAY_BACK_REACH away across the ground */
#define SPRAY_LOW_HEIGHT 5.0F
#define SPRAY_HIGH_HEIGHT 20.0F
#define SPRAY_BACK_REACH 5.0F

int choose_graffiti_motion(Player *player)
{
    Vec3 local;
    int angle;
    float distance;

    njPushMatrixEx();
    njTranslateEx(&player->position);
    rotate_x(player->angle_x);
    rotate_z(player->angle_z);
    rotate_y(player->angle + player_motion_yaw_offset(player));
    njInvertMatrix(0);
    transform_point(&player->target_center, &local);
    njPopMatrixEx();
    angle = game_angle(local.x, -local.z);
    distance = game_sqrt(local.x * local.x + local.z * local.z);
    if (local.y < SPRAY_LOW_HEIGHT) {
        if (angle > ANGLE_QUARTER_TURN && distance > SPRAY_BACK_REACH) {
            return CLIP_SPRAY_BACK_RIGHT;
        }
        if (angle < -ANGLE_QUARTER_TURN && distance > SPRAY_BACK_REACH) {
            return CLIP_SPRAY_BACK_LEFT;
        }
        return CLIP_SPRAY_LOW;
    }
    if (local.y > SPRAY_HIGH_HEIGHT) {
        if (angle > ANGLE_QUARTER_TURN && distance > SPRAY_BACK_REACH) {
            return CLIP_SPRAY_BACK_RIGHT;
        }
        if (angle < -ANGLE_QUARTER_TURN && distance > SPRAY_BACK_REACH) {
            return CLIP_SPRAY_BACK_LEFT;
        }
        return CLIP_SPRAY_HIGH;
    }
    if (angle > (ANGLE_FULL_TURN / 6)) {
        if (angle > (ANGLE_FULL_TURN / 3)) {
            return CLIP_SPRAY_BACK_RIGHT;
        }
        return CLIP_SPRAY_RIGHT;
    }
    if (angle < -(ANGLE_FULL_TURN / 6)) {
        if (angle < -(ANGLE_FULL_TURN / 3)) {
            return CLIP_SPRAY_BACK_LEFT;
        }
        return CLIP_SPRAY_LEFT;
    }
    return CLIP_SPRAY_FORWARD;
}

void request_camera_recenter(Player *player)
{
    if (player_button_pressed(player->task.parent, PLAYER_BUTTON_L)) {
        player->recenter_view = 1;
        player->training_recenter = 1;
    }
}

#pragma opt_common_subs off
void advance_player_aux_motion(Player *player)
{
    int current = player->aux_motion;
    if (player->previous_aux_motion != current) {
        player->aux_frame = 0;
    } else if (current >= 0) {
        advance_motion(
            player->aux_motions[player_aux_motion_choices[current].index],
            &player->aux_frame, MOTION_STEP,
            player_aux_motion_choices[current].clamp);
    }
    player->previous_aux_motion = player->aux_motion;
}
