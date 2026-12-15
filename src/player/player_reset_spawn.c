#include "player/player_input.h"
#include "player/player_movement.h"
#include "task/pool.h"

#define RESET_PAIR(owner, first, second)                                       \
    do {                                                                       \
        Player *dest;                                                          \
        (dest = (owner))->first = 0;                                           \
        dest->second = 0;                                                      \
    } while (0)

#define RESET_TRIPLE(owner, first, second, third)                              \
    do {                                                                       \
        Player *dest;                                                          \
        (dest = (owner))->first = 0;                                           \
        dest->second = 0;                                                      \
        dest->third = 0;                                                       \
    } while (0)

#ifdef __MWERKS__
#pragma opt_common_subs off
#endif
void player_reset_spawn(Player *player, PlayerSpawn *spawn, int set_body_angles)
{
    const Vec3 *position;

    if (player) {
        player->reset_view = 1;
        player->position = *(position = &spawn->position);
        player->speed = spawn->speed;

        RESET_TRIPLE(player, vertical_speed, rise_gravity, gravity);
        RESET_PAIR(player, air_timer, boost_timer);
        RESET_PAIR(player, spawn_ticks, impulse_angle);
        RESET_PAIR(player, impulse_speed, impulse_decay);
        player->resume_action_override = 0;
        RESET_TRIPLE(player, velocity.x, velocity.y, velocity.z);
        RESET_PAIR(player, jump_held, air_peak_y);
        RESET_TRIPLE(player, wall_side, has_edge, air_trick_active);

        player->wall_height = spawn->position.y;
        player->air_peak_y = spawn->position.y;
        player->contact_points[0] = *position;
        player->contact_points[0].y += SPAWN_CONTACT_HEIGHT;
        player->contact_points[1] = *position;
        player->contact_points[1].y += SPAWN_CONTACT_HEIGHT;
        player->contact_points[2] = *position;
        player->contact_points[2].y += SPAWN_CONTACT_HEIGHT;

        player->angle_x = spawn->rotation.x;
        player->angle = spawn->rotation.y;
        player->angle_z = spawn->rotation.z;
        if (set_body_angles) {
            player->body_angles.x = player->angle_x;
            player->body_angles.y = player->angle;
            player->body_angles.z = player->angle_z;
        }

        player->heading_grade = 0;
        player->primary_tag = 0;
        player->turn_motion_rate = 0;
        player->slope_angle = 0;
        player->surface_slope = 0;
        player->surface_heading = 0;
        clear_player_stick_history(player);
        player->lean = 0;
        player->alternate_tricks = 0;
        player->grind_stance = 0;
        player->grind_group = 0;
        player->grind_stop_timer = 0;
        player->grind_ended = 0;
        player->voice_timer = 0;
        player->grind_yaw_offset = 0;
        player->air_motion = ACTION_IDLE;
        player->air_motion_phase = AIR_RISING;
        player->air_tilt = 0;
        player->acceleration = 0;
        player->braking = 0;
        player->finish_brake_motion = 0;
        player->turn_lockout = 0;
        player->hit_angle = 0;
        player->slope_pose_weight = 0;
        player->hit_lock = 0;
        player->fade = 0;
        player->surface_jump = 0;

        clear_bytes(&player->ground_plane, sizeof(player->ground_plane));
        player->wall_heading = 0;
        player->surface_jump_turn[0] = 0;
        player->surface_jump_turn[1] = 0;
        player->duration = 0;
        player->just_spawned = 1;
        player->collision_offset.x = 0;
        player->collision_offset.y = 0;
        player->collision_offset.z = 0;
        player->push.x = 0;
        player->push.y = 0;
        player->push.z = 0;
        player->impulse_angle = 0;
        player->impulse_speed = 0;
        player->impulse_decay = 0;
        player->random_seed = 1;
    }
}
