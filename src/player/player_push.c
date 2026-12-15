#include "player/contact_tags.h"
#include "motion/angles.h"
#include "player/player_contact_motion.h"
#include "motion/vector.h"
#include "player/player.h"
#include "draw/matrix.h"
#pragma opt_common_subs off

void player_apply_push(Player *player)
{
    float speed, limit;
    Vec3 v, forward, velocity;
    njPushMatrixEx();
    njUnitMatrix(0);
    rotate_y(player->angle + ANGLE_HALF_TURN);
    v.x = 0;
    v.y = 0;
    v.z = 1;
    transform_vector(&v, &forward);
    v.x = 0;
    v.y = 0;
    v.z = player->speed;
    transform_vector(&v, &velocity);
    njPopMatrixEx();

    njAddVector(&velocity, &player->push);
    speed = njScalor(&velocity);
    if (njInnerProduct(&velocity, &forward) >= 0) {
        player->speed = speed;
    } else {
        player->speed = -speed;
    }
    if (player->speed > (limit = player->stats->speed_limit)) {
        player->speed = limit;
    }
    if (player->speed < (limit = -player->stats->speed_limit)) {
        player->speed = limit;
    }
    player->push.x = 0;
    player->push.y = 0;
    player->push.z = 0;
}

#pragma opt_common_subs reset
void player_slope_drag(Player *player)
{
    if (player->speed > player->stats->slope_limit) {
        player->speed *= player->stats->slope_drag;
        if (player->speed < player->stats->slope_limit) {
            player->speed = player->stats->slope_limit;
        }
    }
    if (player->speed < -player->stats->slope_limit) {
        player->speed *= player->stats->slope_drag;
        if (player->speed > -player->stats->slope_limit) {
            /* @bug the forward branch clamps here, but this one only returns,
             * so drag can leave a reverse speed inside -slope_limit */
            return;
        }
    }
}

void player_limit_slope_speed(Player *player)
{
    if (player->slope_drag_active) {
        if (player->speed < 0) {
            if (player->heading_grade < -player->settings->grind_flat_angle) {
                player_slope_drag(player);
            }
        } else {
            if (player->heading_grade > player->settings->grind_flat_angle) {
                player_slope_drag(player);
            }
        }
    }
}

#pragma opt_common_subs off
void player_contact_flags(Player *player, int enabled)
{
    if (enabled) {
        player->raise_camera_on_drop =
            has_contact_tag(player->primary_tag, raise_camera_on_drop_tags);
        player->reverse_air_tilt =
            has_contact_tag(player->primary_tag, reverse_air_tilt_tags);
    } else {
        player->raise_camera_on_drop = 0;
        player->reverse_air_tilt = 0;
    }
}
