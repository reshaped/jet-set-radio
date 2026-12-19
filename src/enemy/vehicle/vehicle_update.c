#include "motion/enemy_view.h"
#include "player/player.h"
#include "enemy/enemy_tracking.h"
#include "draw/matrix.h"
#include "motion/vector.h"
#include "enemy/vehicle/enemy_vehicle_init.h"
#include "sound/playback.h"
#include "system/member_offset.h"
#include "stages/group.h"
#include "stages/stage_targets.h"
#include "motion/shadow.h"
#include "motion/discrete.h"
#include "task/pool.h"
#include "task/draw.h"
#ifdef NONMATCHING
#include "midpoint.h"
#endif

#define OWNER(t) (VEHICLE(t)->group->enemy)
#define TARGET(t) (OWNER(t)->group_target)

#pragma opt_common_subs off
#pragma opt_propagation off
void update_vehicle(Task *task)
{
    TargetState *target;
    Player *player = (Player *)find_task(TASK_PLAYER);

    if (VEHICLE(task)->point.flags & ENEMY_DEPARTED) {
        return;
    }
    if (VEHICLE(task)->sound) {
        if (VEHICLE(task)->sound->finished) {
            delete_task(&VEHICLE(task)->sound->task);
            VEHICLE(task)->sound = 0;
        } else {
            position_effect(VEHICLE(task)->sound,
                            &VEHICLE(task)->point.position);
        }
    }
    VEHICLE(task)->point.distance =
        njDistanceP2P(&VEHICLE(task)->point.position, &player->position);
    VEHICLE(task)->actions[VEHICLE(task)->action](task);
    animate_vehicle(task);
    tilt_vehicle(task);
    njPushMatrixEx();
    njTranslateEx(&VEHICLE(task)->point.position);
    rotate_y(VEHICLE(task)->point.rotation.y);
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
    if (VEHICLE(task)->callback) {
        VEHICLE(task)->callback(task);
    }
    if (!(VEHICLE(task)->point.flags & ENEMY_HIDDEN)) {
        if (VEHICLE(task)->point.distance < 50.0F) {
            register_body(VEHICLE(task)->body, 0, task->id);
        }
        /* only a member from placement 1, the first after the origin,
         * updates the group's target */
        if (!VEHICLE(task)->point.index) {
            unsigned offset = MEMBER_OFFSET(EnemyTask, group_target);
            EnemyTask *owner = OWNER(task);
            target = *(TargetState **)((char *)owner + offset);
            if (target) {
                transform_target(target);
                update_target_instance(TARGET(task), 0);
            }
        }
    }
    njPopMatrixEx();
}

void draw_vehicle(Task *task)
{
    int detail, mode;
    Model *model;
    VehicleRanges *ranges;
    Vec3 *direction;

    if (VEHICLE(task)->point.flags & ENEMY_DEPARTED) {
        return;
    }
    ranges = VEHICLE(task)->group->ranges;
    detail =
        set_enemy_detail_fade(VEHICLE(task)->point.bounds, ranges->near_range,
                              ranges->middle_range, ranges->far_range);
#ifdef NONMATCHING
    /* the culled and hidden branches below change flags. a midpoint frame,
     * drawn between ticks, skips them */
    if (port_is_midpoint() &&
        (!detail || (VEHICLE(task)->point.flags & ENEMY_HIDDEN))) {
        return;
    }
#endif
    if (!detail) {
        VEHICLE(task)->point.flags |= VEHICLE_PART_CULLED | MEMBER_CAN_ATTACK;
        VEHICLE(task)->point.flags &= ~ENEMY_HIDDEN;
        if (OWNER(task)->flags & ENEMY_STOP_REQUEST) {
            VEHICLE(task)->point.flags |= ENEMY_DEPARTED;
        }
        return;
    }
#ifdef NONMATCHING
    if (!port_is_midpoint()) {
        VEHICLE(task)->point.flags &= ~VEHICLE_PART_CULLED;
    }
#else
    VEHICLE(task)->point.flags &= ~VEHICLE_PART_CULLED;
#endif
    if (detail == ENEMY_FULL_DETAIL) {
        model = VEHICLE(task)->model;
        mode = MESH_TOON;
        if (!(VEHICLE(task)->point.flags & ENEMY_HIDDEN)) {
            set_mesh_rotation(enemy_shadow_angle -
                              VEHICLE(task)->point.rotation.y);
            draw_motion(VEHICLE(task)->shadow, VEHICLE(task)->base, 0,
                        MESH_ROTATED);
        }
    } else if (detail == ENEMY_LOW_DETAIL) {
        model = VEHICLE(task)->secondary;
        mode = MESH_TOON;
        if (!(VEHICLE(task)->point.flags & ENEMY_HIDDEN)) {
            set_mesh_rotation(enemy_shadow_angle -
                              VEHICLE(task)->point.rotation.y);
            draw_motion(VEHICLE(task)->shadow, VEHICLE(task)->base, 0,
                        MESH_ROTATED);
        }
    } else {
        model = VEHICLE(task)->secondary;
        mode = MESH_EASY;
    }

    if (VEHICLE(task)->point.flags & ENEMY_HIDDEN) {
        if (OWNER(task)->flags & ENEMY_STOP_REQUEST) {
            VEHICLE(task)->point.flags |= ENEMY_DEPARTED;
        }
        return;
    }
    if (!VEHICLE(task)->point.index) {
        unsigned offset = MEMBER_OFFSET(EnemyTask, group_target);
        EnemyTask *owner = OWNER(task);
        if (effect_target_started(*(TargetState **)((char *)owner + offset))) {
            njSetTexture(OWNER(task)->target_textures);
            draw_motion(TARGET(task)->model, VEHICLE(task)->base, 0,
                        MESH_SIMPLE);
        }
    }
    njSetTexture(VEHICLE(task)->textures);
    if (VEHICLE(task)->overlay) {
        motion_render_points(model, VEHICLE(task)->base, 0, mode,
                             VEHICLE(task)->targets);
        njSetTexture(enemy_shared_texture);
        direction = (*VEHICLE(task)->targets)->dst;
        draw_directed_motion(VEHICLE(task)->shared_model,
                             VEHICLE(task)->overlay, direction,
                             VEHICLE(task)->overlay_frame);
    } else {
        draw_motion(model, VEHICLE(task)->base, 0, mode);
    }
    if (VEHICLE(task)->draw_callback) {
        VEHICLE(task)->draw_callback(task);
    }
}
