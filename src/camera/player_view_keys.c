#include "player/skater.h"
#include "camera/view_commands.h"
#include "motion/angles.h"
#include "menu/player_selection.h"
#include "player/player_assets.h"
#include "motion/camera.h"

#pragma opt_common_subs off

/* indices into a skater's key assets, player_keys(id). the finish shot and
 * the defeat shot come first. one shot for each stage_view_mode follows from
 * KEY_FIRST_STAGE */
enum { KEY_FINISH, KEY_DEFEAT, KEY_FIRST_STAGE };

void play_player_view(PlayerView *view, Player *player, int mode)
{
    int id;
    KeyAsset *key;
    Camera camera;
    unsigned frames;

    if (player->character == SKATER_STAND_IN) {
        if (attract_playback) {
            id = ((Scene *)find_task(TASK_SCENE))->selection.character;
        } else {
            id = SKATER_BEAT;
        }
    } else {
        id = player->character;
    }
    switch (mode) {
    case VIEW_MODE_STAGE:
        key = player_keys(id)[view->stage_mode + KEY_FIRST_STAGE];
        break;
    case VIEW_MODE_FINISH:
        key = player_keys(id)[KEY_FINISH];
        break;
    case VIEW_MODE_DEFEAT:
        key = player_keys(id)[KEY_DEFEAT];
        break;
#ifdef NONMATCHING
    default:
        return;
#endif
    }

    if (view->mode != mode) {
        view->mode_frame = 0;
    }
    njPushMatrixEx();
    njTranslateEx(&player->position);
    rotate_x(player->angle_x);
    rotate_z(player->angle_z);
    rotate_y(player->angle + ANGLE_HALF_TURN);
    copy_player_camera(&camera, key->data);
    sample_camera(&camera, key->motion, &view->main, view->mode_frame);
    njPopMatrixEx();

    view->desired_position.x = view->main.position.x;
    view->desired_position.y = view->main.position.y;
    view->desired_position.z = view->main.position.z;
    view->position = view->desired_position;
    view->desired_target.x = player->position.x;
    view->desired_target.y = player->position.y + VIEW_TARGET_HEIGHT;
    view->desired_target.z = player->position.z;
    view->target = view->desired_target;
    view->mode = mode;
    /* mode_frame steps one frame a tick, not MOTION_STEP as update_camera's
     * clips do. PAL50 thus plays this clip at 25 frames a second, not 30 */
    view->mode_frame++;
    frames = key->motion->frames;
    if (view->mode_frame >= frames) {
        view->mode_frame = -1.0F + frames;
        if (view->mode == VIEW_MODE_STAGE) {
            view->mode = VIEW_MODE_RESET;
            player->stage_view = 0;
        }
    }
}
