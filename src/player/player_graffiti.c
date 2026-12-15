#include "player/player_pose.h"
#include "player/player_sound.h"
#include "player/player_hits.h"
#include "motion/math.h"
#include "player/player_graffiti.h"
#include "draw/matrix.h"
#include "system/member_offset.h"

#pragma opt_common_subs off

void start_player_graffiti(Player *player)
{
    unsigned i;
#ifdef __MWERKS__
    unsigned stroke_offset;
#endif

    player->spray_state = SPRAY_SETUP;
    player->graffiti_group = player->target->object->group;
#ifdef __MWERKS__
    /* CodeWarrior's arm reads the target's stroke through the field's byte
     * offset, kept in stroke_offset */
    player->stroke_index =
        *(unsigned *)((char *)player->target +
                      (stroke_offset = MEMBER_OFFSET(TargetState, stroke)));
#else
    player->stroke_index = player->target->stroke;
#endif
    player->stroke_count = player->target->point_count;
    player->graffiti_sequence = 0;
    player->angle_x = 0;
    player->angle = 0;
    player->angle_z = 0;
    player->body_angles.x = 0;
    player->body_angles.y = 0;
    player->body_angles.z = 0;
    player->speed = 0;
    player->collision_offset.x = 0;
    player->collision_offset.y = 0;
    player->collision_offset.z = 0;
    player->push.x = 0;
    player->push.y = 0;
    player->push.z = 0;
    player->impulse_angle = 0;
    player->impulse_speed = 0;
    player->impulse_decay = 0;
    player->used_cameras = 0;

    for (i = 0; i < GRAFFITI_CAMERA_COUNT; ++i) {
        player->camera_order[i] = i;
    }
    /* shuffle camera_order: swap each entry with one player_random picks.
     * CodeWarrior's arm reaches the picked entry through its byte offset */
    for (i = 0; i < GRAFFITI_CAMERA_COUNT; ++i) {
#ifdef __MWERKS__
        unsigned offset =
            player_random(player, GRAFFITI_CAMERA_COUNT) * sizeof(int);
        int camera = *(int *)((char *)player->camera_order + offset);
        *(int *)((char *)player->camera_order + offset) =
            player->camera_order[i];
#else
        unsigned slot = player_random(player, GRAFFITI_CAMERA_COUNT);
        int camera = player->camera_order[slot];
        player->camera_order[slot] = player->camera_order[i];
#endif
        player->camera_order[i] = camera;
    }

    if (!player->target->spray_started) {
        player->target->stroke = 0;
        player->target->spray_started = 1;
    }
    player->camera_index = 0;
    player->update = update_player_graffiti;
    query_target_volume(&player->position, player->target,
                        &player->target_volume);
    player->can_spray = 0;
    player->gesture_angle = player_stick_angle(player->task.parent);
    player->gesture_length = player_stick_length(player->task.parent);
    player->target->active = 1;
    clear_player_overlay(player, 1);
    player->state = PLAYER_STATE_GRAFFITI;
}

#pragma opt_propagation off

static inline void select_graffiti_camera(Player *player)
{
#ifdef NONMATCHING
    player->effect_camera =
        next_graffiti_camera(player, player->target->object->camera_mask);
#else
    unsigned mask;
    unsigned i;
    unsigned bit;

    mask = player->target->object->camera_mask & GRAFFITI_CAMERA_MASK;
    i = 0;
    do {
        ++player->camera_index;
        if (player->camera_index >= GRAFFITI_CAMERA_COUNT) {
            player->camera_index = 0;
        }
        /* @bug !bit is 0 for any camera, so this loop never picks one. the
         * loop below takes the next permitted camera, used or not */
        if ((mask & (bit = 1U << player->camera_order[player->camera_index])) &&
            (player->used_cameras & !bit)) {
            player->used_cameras |=
                1U << player->camera_order[player->camera_index];
            break;
        }
    } while (++i < GRAFFITI_CAMERA_COUNT);
    if (i < GRAFFITI_CAMERA_COUNT) {
        player->effect_camera = player->camera_order[player->camera_index];
    } else {
        i = 0;
        do {
            ++player->camera_index;
            if (player->camera_index >= GRAFFITI_CAMERA_COUNT) {
                player->camera_index = 0;
            }
            if (mask & (1U << player->camera_order[player->camera_index])) {
                player->used_cameras |=
                    1U << player->camera_order[player->camera_index];
                break;
            }
        } while (++i < GRAFFITI_CAMERA_COUNT);
        if (i < GRAFFITI_CAMERA_COUNT) {
            player->effect_camera = player->camera_order[player->camera_index];
        } else {
            for (;;) {
            }
        }
    }

#endif
    if (player->target_volume < 0) {
        player->custom_camera = 0;
    } else {
        unsigned volume;

        player->custom_camera = 1;
        volume = player->target_volume;
        player->camera_position = player->target->volumes[volume].position;
        volume = player->target_volume;
        player->camera_target = player->target->volumes[volume].contact;
        volume = player->target_volume;
        player->camera_fov = player->target->volumes[volume].camera_fov;
        volume = player->target_volume;
        player->camera_duration =
            player->target->volumes[volume].camera_duration;
    }
    njSetMatrix(MATRIX_ARG(player->effect_matrix),
                MATRIX_ARG(player->target->matrix));
}

void update_player_graffiti(Player *player)
{
    int slot;
    TargetState *target;
    float strength;
    HitHandler hit;

    if (player_should_defeat(player)) {
        player_defeat(player, ACTION_TIME_UP);
        return;
    }
    hit = graffiti_hits[check_player_hit(player, &slot, &strength, 1)];
    if (hit) {
        interrupt_graffiti(player);
        if (hit(player, slot, strength)) {
            return;
        }
        resume_after_graffiti(player);
        return;
    }
    if (count_player_attackers(player) > 0) {
        exit_graffiti(player, 0);
        return;
    }
    if (player_should_defeat(player)) {
        exit_graffiti(player, 0);
        return;
    }
    player->view_action = PLAYER_VIEW_GRAFFITI;
    switch (player->spray_state) {
    case SPRAY_SETUP:
        if (player->stroke_index >= player->stroke_count) {
            exit_graffiti(player, 0);
            return;
        }
        if (player->spray_count <= 0) {
            player_effect_11(player);
            exit_graffiti(player, 0);
            return;
        }
        target = player->target;
        player->position = target->points[player->stroke_index].position;
        player->contact_points[0] = player->position;
        player->contact_points[0].y += 14;
        player->contact_points[1] = player->position;
        player->contact_points[1].y += 14;
        player->contact_points[2] = player->position;
        player->contact_points[2].y += 14;
        if (player->target->points[player->stroke_index].radial_facing) {
            player->angle = player->body_angles.y =
                game_angle(player->position.x - player->target->center.x,
                           player->position.z - player->target->center.z);
        } else {
            player->angle = player->body_angles.y =
                game_angle(player->target->normal.x, player->target->normal.z);
        }

        select_graffiti_camera(player);
        player->gesture_state = GESTURE_FIND_START;
        player->gesture_index = 0;
        player->gesture_reset = 0;
        player->graffiti_bonus = 0;
        player->stroke_progress = 0;
        choose_spray_start(player);
        create_graffiti_prompt(player);
        player->motion_done = 0;
        ++player->spray_state;
        /* fall through */
    case SPRAY_WAIT_FOR_GESTURE:
        if (player->motion_done) {
            choose_spray_idle(player);
        }
        switch (read_graffiti_gesture(player)) {
        case GESTURE_ACTIVE:
            ++player->spray_state;
            break;
        case GESTURE_COMPLETE:
            complete_graffiti_stroke(player);
            break;
        case GESTURE_MISSED:
            miss_graffiti_stroke(player);
            break;
        }
        break;
    case SPRAY_PAINTING:
        if (player->motion_done) {
            choose_spray_idle(player);
        }
        advance_graffiti_paint(player);
        switch (read_graffiti_gesture(player)) {
        case GESTURE_COMPLETE:
            complete_graffiti_stroke(player);
            break;
        case GESTURE_MISSED:
            miss_graffiti_stroke(player);
            break;
        }
        break;
    case SPRAY_WAIT_FOR_PROMPT:
        if (player->motion_done) {
            choose_spray_idle(player);
        }
        if (!find_task(player->prompt_task)) {
            player->spray_state = SPRAY_SETUP;
        }
        break;
    }
    player->gesture_angle = player_stick_angle(player->task.parent);
    player->gesture_length = player_stick_length(player->task.parent);
    if (player->target) {
        copy_target_point(&player->target->center, &player->graffiti_point);
        refresh_target_paint(player->target);
    }
    query_target_volume(&player->position, player->target,
                        &player->target_volume);
    if (player_button_pressed(player->task.parent, PLAYER_BUTTON_L)) {
        exit_graffiti(player, 0);
    } else if (player_button_pressed(player->task.parent, PLAYER_BUTTON_A)) {
        exit_graffiti(player, 1);
    }
}
