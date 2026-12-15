#pragma opt_common_subs off
#include "motion/enemy_view.h"
#include "enemy/enemy_tracking.h"
#include "draw/matrix.h"
#include "motion/vector.h"
#include "enemy/turban/turban.h"
#include "enemy/enemy_sound_slots.h"
#include "player/player.h"
#include "stages/stage_targets.h"
#include "motion/shadow.h"
#ifdef NONMATCHING
#include "midpoint.h"
#endif

#define TARGET(e) ((e)->owner->group_target)

void update_turban(Task *task)
{
    Turban *enemy = (Turban *)task;
    SoundEffect *sound;
    if (enemy->owner->flags & ENEMY_DEPARTED) {
        return;
    }
    if (enemy->owner->flags & ENEMY_STOP_REQUEST) {
        enemy->owner->leader = 0;
        enemy->owner->follower = 0;
        enemy->state = TURBAN_WAIT_FOR_PATROL;
    }

    if (enemy->sounds[TURBAN_SOUND_ACTION]) {
        if (enemy->sounds[TURBAN_SOUND_ACTION]->finished) {
            delete_task(&enemy->sounds[TURBAN_SOUND_ACTION]->task);
            enemy->sounds[TURBAN_SOUND_ACTION] = 0;
        } else {
            position_effect(enemy->sounds[TURBAN_SOUND_ACTION],
                            &enemy->owner->position);
        }
    }

    if (enemy->sounds[TURBAN_SOUND_MOVE]) {
        if (enemy->sounds[TURBAN_SOUND_MOVE]->finished) {
            delete_task(&enemy->sounds[TURBAN_SOUND_MOVE]->task);
            enemy->sounds[TURBAN_SOUND_MOVE] = 0;
        } else {
            position_effect(enemy->sounds[TURBAN_SOUND_MOVE],
                            &enemy->owner->position);
        }
    }

    if (enemy->sounds[TURBAN_SOUND_CONTACT]) {
        if (enemy->sounds[TURBAN_SOUND_CONTACT]->finished) {
            delete_task(&enemy->sounds[TURBAN_SOUND_CONTACT]->task);
            enemy->sounds[TURBAN_SOUND_CONTACT] = 0;
        } else {
            position_effect(enemy->sounds[TURBAN_SOUND_CONTACT],
                            &enemy->owner->position);
        }
    }
    if (TARGET(enemy) && !(enemy->owner->flags & TURBAN_TARGET_CLEARED) &&
        TARGET(enemy)->completed) {
        enemy->owner->flags |= TURBAN_INTERRUPT_PENDING | TURBAN_TARGET_CLEARED;
    }
    resolve_turban_contacts(enemy);
    turban_states[enemy->state](task);
    enemy->owner->distance =
        njDistanceP2P(&enemy->owner->position, &enemy->owner->player->position);
    sound = enemy->sounds[TURBAN_SOUND_MOVE];
    if (!sound && enemy->owner->speed != 0.0F) {
        offer_enemy_group_sound(&enemy->owner->position, enemy->owner->count);
    } else if (sound && enemy->owner->speed == 0.0F) {
        delete_task(&sound->task);
        enemy->sounds[TURBAN_SOUND_MOVE] = 0;
    }
    animate_turban(enemy);
    tilt_turban(enemy);
    if (enemy->state >= TURBAN_START_TRAIL &&
        enemy->state <= TURBAN_END_TRAIL) {
        update_turban_trail(enemy);
    }
    njPushMatrixEx();
    njTranslateEx(&enemy->owner->position);
    rotate_y(enemy->owner->rotation.y);
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
    register_turban_collision(enemy);
    if (!(enemy->owner->flags & ENEMY_HIDDEN)) {
        if (TARGET(enemy) && !TARGET(enemy)->completed) {
            transform_target(TARGET(enemy));
            update_target_instance(TARGET(enemy), 0);
        }
        add_target_contact(&enemy->owner->position);
    }
    njPopMatrixEx();
}

void draw_turban(Task *task)
{
    int detail, mode;
    if (TURBAN(task)->owner->flags & (ENEMY_DEPARTED | ENEMY_HIDDEN)) {
        return;
    }
    if (TURBAN(task)->state >= TURBAN_START_TRAIL &&
        TURBAN(task)->state <= TURBAN_END_TRAIL) {
        draw_turban_trail(TURBAN(task));
    }
    detail = set_enemy_detail_fade(&turban_bounds, turban_settings.near_range,
                                   turban_settings.far_range,
                                   turban_settings.view_range);
    if (!detail) {
#ifdef NONMATCHING
        if (port_is_midpoint()) {
            return;
        }
#endif
        if (TURBAN(task)->owner->flags & ENEMY_STOP_REQUEST) {
            TURBAN(task)->owner->flags |= ENEMY_DEPARTED;
        }
        return;
    }
#ifdef NONMATCHING
    Model *previous = TURBAN(task)->model;
#endif
    if (detail == ENEMY_FULL_DETAIL) {
        TURBAN(task)->model = turban_models[0];
        mode = MESH_TOON;
        set_mesh_rotation(enemy_shadow_angle - TURBAN(task)->owner->rotation.y);
        draw_motion(TURBAN(task)->shadow, TURBAN(task)->pose, 0.0F,
                    MESH_ROTATED);
    } else if (detail == ENEMY_LOW_DETAIL) {
        TURBAN(task)->model = turban_lod_model;
        mode = MESH_TOON;
        set_mesh_rotation(enemy_shadow_angle - TURBAN(task)->owner->rotation.y);
        draw_motion(TURBAN(task)->shadow, TURBAN(task)->pose, 0.0F,
                    MESH_ROTATED);
    } else {
        TURBAN(task)->model = turban_lod_model;
        mode = MESH_EASY;
    }
    if (draw_target_effect(TARGET(TURBAN(task)),
                           &TURBAN(task)->owner->target_frame)) {
        njSetTexture(TURBAN(task)->owner->target_textures);
        draw_motion(TARGET(TURBAN(task))->model, TURBAN(task)->pose, 0.0F,
                    MESH_SIMPLE);
    }
    njSetTexture(TURBAN(task)->textures);
    draw_motion(TURBAN(task)->model, TURBAN(task)->pose, 0.0F, mode);
#ifdef NONMATCHING
    if (port_is_midpoint()) {
        TURBAN(task)->model = previous;
    }
#endif
}
