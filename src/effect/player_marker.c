#include "timing.h"
#include "motion/motion.h"
#include "task/demo_capture.h"
#include "draw/matrix.h"
#include "event/attract.h"
#include "effect/player_effects.h"

#define MARKER(task) ((PlayerMarker *)(task))
#define DEPTH_OFFSET (-2.0F)

void init_player_marker(Task *task)
{
    if (task->parent && task->parent->id != TASK_PLAYER) {
        setup_task_work(task, WORK_REPEAT_REFERENCE, task->parent->id);
    }
    MARKER(task)->textures[0] = *capture_slots[0];
    MARKER(task)->textures[1] = *capture_slots[1];
    MARKER(task)->textures[2] = *capture_slots[2];
    MARKER(task)->textures[3] = *capture_slots[3];
    MARKER(task)->models[0] = player_effect_models[EFFECT_MARKER_SMALL];
    MARKER(task)->models[1] = player_effect_models[EFFECT_MARKER_SMALL];
    MARKER(task)->models[2] = player_effect_models[EFFECT_MARKER_LARGE];
    MARKER(task)->models[3] = player_effect_models[EFFECT_MARKER_XL];
    MARKER(task)->icon = player_effect_models[EFFECT_MARKER_ICON];
    MARKER(task)->motion = player_effect_motions[EFFECT_MARKER_ICON];
    MARKER(task)->frame = 0;
    MARKER(task)->group_scale = 0;
    MARKER(task)->group = -1;
    MARKER(task)->icon_scale = 0;
    MARKER(task)->animated = 0;
}

#define SCALE_STEP (1.0F / (0.2F * GAME_TICKS_PER_SECOND))

void update_player_marker(Task *task)
{
    PlayerMarker *marker = MARKER(task);
    Player *player;
    Task *owner;
    marker->visible = 0;
    player = (Player *)task->parent;
    owner = find_task(TASK_HUD_ROOT);
    if (player && owner && !attract_playback) {
        if (player->marker_visible || player->marker_animated) {
            marker->visible = 1;
            marker->animated = player->marker_animated;
            marker->icon_scale += SCALE_STEP;
            if (marker->icon_scale > 1) {
                marker->icon_scale = 1;
            }
        } else {
            marker->icon_scale -= SCALE_STEP;
            if (marker->icon_scale <= 0) {
                marker->icon_scale = 0;
            } else {
                marker->visible = 1;
            }
        }

        /* the group's model shrinks away before group takes a new
         * target_group, then grows back. target_group indexes the four models
         * and textures unchecked. while can_spray is set, it must be 0 to 3 */
        if (player->state == PLAYER_STATE_GRAFFITI) {
            marker->group_scale = 0;
        } else if (player->can_spray) {
            marker->visible = 1;
            if (player->target_group == marker->group) {
                marker->group_scale += SCALE_STEP;
                if (marker->group_scale > 1) {
                    marker->group_scale = 1;
                }
            } else {
                marker->group_scale -= SCALE_STEP;
                if (marker->group_scale <= 0) {
                    marker->group_scale = 0;
                    marker->group = player->target_group;
                }
            }
        } else {
            marker->group_scale -= SCALE_STEP;
            if (marker->group_scale <= 0) {
                marker->group_scale = 0;
            } else {
                marker->visible = 1;
            }
        }
        njPushMatrixEx();
        njTranslateEx(&player->voice_position);
        task->flags |= TASK_MATRIX;
        njGetMatrix(MATRIX_ARG(task->matrix));
        njPopMatrixEx();
        advance_motion(marker->motion, &marker->frame, MOTION_STEP,
                       MOTION_LOOP);
    }
}

void draw_player_marker(Task *task)
{
    Vec3 origin, point;
    if (origin_visible(EFFECT_CULL_RADIUS, EFFECT_DRAW_DISTANCE) &&
        !queue_disabled && MARKER(task)->visible) {
        PlayerMarker *marker = MARKER(task);
        origin.z = origin.y = origin.x = 0;
        transform_point(&origin, &point);
        if (marker->icon_scale > 0) {
            if (marker->animated) {
                njPushMatrixEx();
                njUnitRotPortion(0);
                scale_matrix(-marker->icon_scale, -marker->icon_scale, -1);
                njControl3D(0);
                draw_easy_motion_offset(marker->icon, marker->motion,
                                        marker->frame, 0, 0,
                                        point.z + DEPTH_OFFSET);
                njPopMatrixEx();
            } else {
                njPushMatrixEx();
                njUnitRotPortion(0);
                scale_matrix(-marker->icon_scale, -marker->icon_scale, -1);
                njControl3D(0);
                draw_easy_model_offset(marker->icon, 0, 0,
                                       point.z + DEPTH_OFFSET);
                njPopMatrixEx();
            }
        }
        if (marker->group_scale > 0) {
            njPushMatrixEx();
            njUnitRotPortion(0);
            scale_matrix(marker->group_scale, -marker->group_scale, -1);
            njControl3D(0);
            njSetTexture(marker->textures[marker->group]);
            draw_easy_model_offset(marker->models[marker->group], 0, 0,
                                   point.z + DEPTH_OFFSET);
            njPopMatrixEx();
        }
    }
}
