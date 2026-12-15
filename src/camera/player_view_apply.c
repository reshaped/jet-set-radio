#include "motion/shadow.h"
#include "camera/view.h"
#include "draw/ninja_state.h"
#include "camera/camera.h"
#include "camera/view_commands.h"
#include "draw/chunk_light.h"

#pragma opt_common_subs off

void reset_player_view(PlayerView *view)
{
    Player *player;

    njInitCamera(&view->main);
    njInitCamera(&view->alternate);
    njInitCamera(&view->current);

    player = (Player *)view->task.parent;
    if (player) {
        view->height_offset = 0;
        view->fov = VIEW_CHASE_FOV;
        view->mode = VIEW_MODE_RESET;
        njPushMatrixEx();
        njTranslateEx(&player->position);
        rotate_y(player->angle);
        transform_point(&player_camera_offset, &view->position);
        transform_point(&player_camera_target_offset, &view->target);
        njPopMatrixEx();
        view->desired_position = view->position;
        view->desired_target = view->target;
        /* distance holds the skater's yaw, not a length, until
         * track_player_view measures it again before any read */
        view->angle = 0;
        view->distance = player->angle;
    } else {
        for (;;) {
        }
    }

    view->frame = 0;
    view->elapsed = 0;
    view->mode_frame = 0;
}

void apply_player_view(Camera *camera, ViewLighting *light)
{
    Vec3 direction;

    njSetCamera(camera);
    current_camera = *camera;
    transform_vector(&light->light, &direction);
    njUnitVector(&direction);
    njCnkSetSimpleLightColor(light->simple_color.x, light->simple_color.y,
                             light->simple_color.z);
    njCnkSetSimpleLight(direction.x, direction.y, direction.z);
    njCnkSetSimpleLightIntensity(light->simple_intensity,
                                 light->simple_ambient);
    set_chunk_light_direction(direction.x, direction.y, direction.z);
    set_chunk_light_intensity(light->intensity, light->ambient);
    set_chunk_light_colors(light->color, light->dark_color);
    njCnkSetEasyLightColor(light->easy_color.x, light->easy_color.y,
                           light->easy_color.z);
    njCnkSetEasyLight(direction.x, direction.y, direction.z);
    njCnkSetEasyLightIntensity(light->easy_intensity, light->easy_ambient);
    set_light_vector(&direction, SHADOW_EXTRUSION);
    set_camera_target(&camera->position);
}

void copy_player_camera(Camera *dest, Camera *source)
{
    Camera camera;

    njInitCamera(&camera);
    *dest = *source;
    dest->near_clip = camera.near_clip;
    dest->far_clip = camera.far_clip;
    dest->lx = camera.lx;
    dest->ly = camera.ly;
}
