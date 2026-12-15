#include "timing.h"
#include "camera/view_commands.h"
#include "motion/angles.h"
#include "draw/matrix.h"
#include "motion/camera.h"
#include "effect/effect_camera.h"

/* a custom camera's first field of view depends on its horizontal distance
 * to its target. it is NEAR_FOV within ZOOM_NEAR units and FAR_FOV,
 * 10 degrees rounded down, beyond ZOOM_FAR. between the two it is linear in
 * the distance */
enum { NEAR_FOV = ANGLE_QUARTER_TURN, FAR_FOV = 0x71c };
#define ZOOM_NEAR 20.0F
#define ZOOM_FAR 200.0F

/* return effect_cameras[id]. under CodeWarrior, camera_entry adds the
 * entry's byte offset to the table's address as integers */
static inline EffectCamera *camera_entry(int id)
{
#ifdef __MWERKS__
    unsigned offset = id * sizeof(*effect_cameras);
    unsigned table = (unsigned)effect_cameras;
    return *(EffectCamera **)(offset + table);
#else
    return effect_cameras[id];
#endif
}

#ifdef __MWERKS__
#pragma opt_common_subs off
#pragma opt_propagation off
#endif
void effect_player_view(PlayerView *view, Player *player)
{
#ifdef NONMATCHING
    float desired_step =
        (player->camera_duration > 0.0F)
            ? (1.0F / (player->camera_duration * GAME_TICKS_PER_SECOND))
            : 1.0F;
    if (view->mode != VIEW_MODE_EFFECT ||
        player->effect_camera != view->effect_camera ||
        (player->custom_camera &&
         (view->effect_step <= 0.0F || view->effect_step != desired_step ||
          view->effect_position.x != player->camera_position.x ||
          view->effect_position.y != player->camera_position.y ||
          view->effect_position.z != player->camera_position.z ||
          view->effect_target.x != player->camera_target.x ||
          view->effect_target.y != player->camera_target.y ||
          view->effect_target.z != player->camera_target.z ||
          view->final_fov != player->camera_fov))) {
#else
    if (view->mode != VIEW_MODE_EFFECT ||
        player->effect_camera != view->effect_camera) {
#endif
        view->mode_frame = 0;
        if (player->custom_camera) {
            float distance;
            view->effect_position = player->camera_position;
            view->effect_target = player->camera_target;
            distance = horizontal_distance(&view->effect_target,
                                           &view->effect_position);
            if (distance > ZOOM_FAR) {
                view->initial_fov = FAR_FOV;
            } else if (distance < ZOOM_NEAR) {
                view->initial_fov = NEAR_FOV;
            } else {
                view->initial_fov =
                    FAR_FOV + (int)((1 - (distance + (-ZOOM_NEAR)) /
                                             (ZOOM_FAR - ZOOM_NEAR)) *
                                    (NEAR_FOV - FAR_FOV));
            }
            view->final_fov = player->camera_fov;
            view->effect_weight = 0;
#ifdef NONMATCHING
            view->effect_step = desired_step;
#else
            view->effect_step =
                1.0F / (player->camera_duration * GAME_TICKS_PER_SECOND);
#endif
        }
    }

    if (player->custom_camera) {
        float weight = view->effect_weight;
        Vec3 direction;
        float x, y, z;
        int fov;
        float delta_x, shift_x, upper_y, upper_z, shift_y, shift_z;

        view->main.position = view->effect_position;
        x = view->effect_target.x;
        y = view->effect_target.y;
        upper_y = player->upper_position.y;
        z = view->effect_target.z;
        upper_z = player->upper_position.z;
        delta_x = player->upper_position.x - x;
        shift_x = delta_x * weight;
        shift_y = (upper_y - y) * weight;
        shift_z = (upper_z - z) * weight;
        x = shift_x + x;
        y = shift_y + y;
        z = shift_z + z;
        direction.x = x - view->effect_position.x;
        direction.y = y - view->effect_position.y;
        direction.z = z - view->effect_position.z;
        njUnitVector(&direction);
        view->main.direction = direction;
        fov = view->initial_fov;
        view->main.angle = fov + (int)((view->final_fov - fov) * weight);
        view->main.roll = 0;

        view->desired_position.x = view->main.position.x;
        view->desired_position.y = view->main.position.y;
        view->desired_position.z = view->main.position.z;
        view->position = view->desired_position;
        view->desired_target = player->upper_position;
        view->target = player->upper_position;

        view->effect_weight += view->effect_step;
        if (view->effect_weight >= 1) {
            view->effect_weight = 1;
        }
    } else {
        float matrix[4][4];
        Camera camera;
        unsigned frames;

        njPushMatrixEx();
        njSetMatrix(MATRIX_ARG(matrix), MATRIX_ARG(player->effect_matrix));
        matrix[3][0] = player->position.x;
        matrix[3][1] = player->position.y;
        matrix[3][2] = player->position.z;
        njSetMatrix(0, MATRIX_ARG(matrix));
        copy_player_camera(&camera,
                           camera_entry(player->effect_camera)->camera);
        sample_camera(&camera, effect_cameras[player->effect_camera]->motion,
                      &view->main, view->mode_frame);
        njPopMatrixEx();

        view->desired_position.x = view->main.position.x;
        view->desired_position.y = view->main.position.y;
        view->desired_position.z = view->main.position.z;
        view->position = view->desired_position;
        view->desired_target = player->upper_position;
        view->target = player->upper_position;

        /* mode_frame steps one frame a tick, not MOTION_STEP as update_camera's
         * clips do. PAL50 thus plays this clip at 25 frames a second, not 30 */
        view->mode_frame++;
        frames = effect_cameras[player->effect_camera]->motion->frames;
        if (view->mode_frame >= frames) {
            /* the clip needs a frame: with none this holds frame -1 */
            view->mode_frame = -1.0F + frames;
        }
#ifdef NONMATCHING
        /* the port's test above takes a zero step for a custom camera not yet
         * set up. the original sets one up only when the mode or the
         * effect_camera changes */
        view->effect_step = 0.0F;
#endif
    }

    view->effect_camera = player->effect_camera;
    view->mode = VIEW_MODE_EFFECT;
}
#ifdef __MWERKS__
#pragma opt_common_subs reset
#pragma opt_propagation reset
#endif
