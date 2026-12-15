#include "motion/vector.h"
#include "camera/view_commands.h"

#pragma opt_common_subs off

void region_player_view(PlayerView *view, Player *player)
{
    Vec3 direction;
    int fov;

    view->desired_position = player->view_region->position;
    view->position = view->desired_position;
    if (player->view_region->target_mode == REGION_FIXED_TARGET) {
        view->desired_target = player->view_region->target;
    } else {
        view->desired_target = player->upper_position;
        view->desired_target.y = player->wall_height + VIEW_TARGET_HEIGHT;
    }
    view->target = view->desired_target;

    if (player->view_region->interpolate_fov) {
        int near_fov;
        int far_fov;
        float distance, start, end;

        near_fov = player->view_region->fov_keys[0].fov;
        far_fov = player->view_region->fov_keys[1].fov;
        distance = horizontal_distance(&player->view_region->position,
                                       &player->position);
        start = horizontal_distance(&player->view_region->fov_keys[0].position,
                                    &player->view_region->position);
        end = horizontal_distance(&player->view_region->fov_keys[1].position,
                                  &player->view_region->position);

        if (distance < start) {
            fov = near_fov;
        } else if (distance > end) {
            fov = far_fov;
        } else {
            if (end == start) {
                distance = 0;
            } else {
                distance = (distance - start) / (end - start);
            }
            fov = (far_fov - near_fov) * distance + near_fov;
        }
        view->fov = fov;
    } else {
        view->fov = player->view_region->fov;
    }
    view->roll = player->view_region->roll;
    view->angle = game_angle(view->desired_position.x - view->desired_target.x,
                             view->desired_position.z - view->desired_target.z);
    view->main.position.x = view->position.x;
    view->main.position.y = view->position.y;
    view->main.position.z = view->position.z;
    direction.x = view->target.x - view->position.x;
    direction.y = view->target.y - view->position.y;
    direction.z = view->target.z - view->position.z;
    njUnitVector(&direction);
    view->main.direction.x = direction.x;
    view->main.direction.y = direction.y;
    view->main.direction.z = direction.z;
    view->main.angle = view->fov;
    view->main.roll = view->roll;
    view->mode = VIEW_MODE_ALIGNED;
}
