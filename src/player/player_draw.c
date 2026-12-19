#include "draw/ninja_state.h"
#include "graffiti/graffiti_strokes.h"
#include "motion/mesh.h"
#include "draw/player_digits.h"
#include "system/timer.h"
#include "motion/angles.h"
#include "timing.h"
#include "stages/stage_targets.h"
#include "draw/material.h"
#include "draw/matrix.h"
#include "effect/effect_motion.h"
#if defined(DREAMCAST) && SHINE_SCENERY
#include "game.h"
#include "motion/shadow.h"
#include "task/queue.h"
#include <dc/render.h>
#endif

#define ABS_VALUE(x) ((x) < 0.0F ? -(x) : (x))

/* depths from the camera. the far model replaces the near one past
 * FAR_MODEL_DEPTH, and fades out over FADE_DEPTH from FADE_START.
 * overlay_model draws within OVERLAY_DEPTH */
#define FAR_MODEL_DEPTH 500.0F
#define FADE_START 750.0F
#define FADE_DEPTH 250.0F
#define OVERLAY_DEPTH 300.0F

/* the PlayerEffectAsset drawn at a stage target's marker during its first
 * stroke */
enum { EFFECT_TARGET_MARKER = 17 };

#if defined(DREAMCAST) && SHINE_SCENERY
/* The pose lives through draw_frame. The task's matrix and the camera's
 * light can change before the stage has drawn its receivers. */
static struct {
    NinjaMatrix matrix;
    Vec3 light;
    float length;
    Model *model;
    Motion *pose;
} player_shadow;

static void draw_body(Player *player)
{
    int primary = !(player->flags & PLAYER_SECONDARY);
    if (primary) {
        skater_receiver_begin(player->model);
    }
    draw_motion(player->model, player->current_pose, 0, MESH_TOON);
    if (primary) {
        skater_receiver_end();
    }
}

static void draw_overlay(Player *player)
{
    if (player_shadow.model || (player->flags & PLAYER_SECONDARY) ||
        queue_paused || !shadow_ground_begin()) {
        draw_motion(player->overlay_model, player->current_pose, 0,
                    MESH_SHADOW);
        return;
    }
    njGetMatrix(&player_shadow.matrix);
    player_shadow.light = light_vector;
    player_shadow.length = light_length;
    player_shadow.model = player->overlay_model;
    player_shadow.pose = player->current_pose;
}

void draw_deferred_player_shadow(void)
{
    if (!player_shadow.model) {
        return;
    }
    Vec3 light = light_vector;
    float length = light_length;
    /* Only the skater's modifier volumes and the translucent readout
     * follow. A Passport handoff leaves main before it flips the bank. */
    if (display_enabled && !queue_paused && !passport_requested() &&
        !render_enabled()) {
        opaque_list_close();
    }
    shadow_ground_use();
    njPushMatrix(&player_shadow.matrix);
    set_light_vector(&player_shadow.light, player_shadow.length);
    draw_motion(player_shadow.model, player_shadow.pose, 0, MESH_SHADOW);
    set_light_vector(&light, length);
    njPopMatrixEx();
    shadow_ground_end();
    player_shadow.model = 0;
}
#endif

#pragma opt_common_subs off
static inline void draw_far_player(Player *player, NinjaMaterial *material,
                                   float depth)
{
    if (depth < FADE_START) {
        material->alpha = 0;
    } else {
        material->alpha = -(depth + -FADE_START) / FADE_DEPTH;
        if (material->alpha < -1.0F) {
            material->alpha = -1.0F;
        }
    }
    njControl3D(NJD_CONTROL_3D_OFFSET_MATERIAL | NJD_CONTROL_3D_SHADOW |
                NJD_CONTROL_3D_CNK_CONSTANT_ATTR);
    njSetConstantAttr(-1, NJD_FST_UA);
    set_constant_material(material);
    njSetTexture(player->far_textures);
    draw_motion(player->far_model, player->current_pose, 0, MESH_TOON);
}

void draw_player(Player *player)
{
    NinjaMaterial material;
    Vec3 center;
    float depth;
    float flash;
    unsigned start;
    int digit;

    if (player->flags & PLAYER_SECONDARY) {
        center.x = 0;
        center.y = 0;
        center.z = 0;
        if (!sphere_depth_visible(&center, PLAYER_CULL_RADIUS,
                                  PLAYER_DRAW_DISTANCE, &depth)) {
            return;
        }
    } else {
        depth = 0;
    }
    start = syTmrGetCount();
    material.alpha = 0;
    material.red = 0;
    material.green = 0;
    material.blue = 0;
    if (!(player->flags & PLAYER_SECONDARY)) {
        if (player->hit_timer > 0) {
            flash = ABS_VALUE(njSin((player->spawn_ticks << 16) /
                                    (GAME_TICKS_PER_SECOND * 0.5F))) *
                    0.5F;
            material.red = flash;
            material.blue = material.green = -flash;
        } else if (player->health_flash_timer > 0) {
            flash = ABS_VALUE(njSin((player->spawn_ticks << 16) /
                                    GAME_TICKS_PER_SECOND)) *
                    0.5F;
            material.green = material.red = -flash;
            material.blue = flash;
        }
    }

    if (player->flags & PLAYER_FORCE_FAR_MODEL) {
        draw_far_player(player, &material, depth);
    } else if (depth > FAR_MODEL_DEPTH) {
        draw_far_player(player, &material, depth);
    } else {
        njControl3D(NJD_CONTROL_3D_OFFSET_MATERIAL | NJD_CONTROL_3D_SHADOW |
                    NJD_CONTROL_3D_CNK_CONSTANT_ATTR);
        njSetConstantAttr(-1, NJD_FST_UA);
        set_constant_material(&material);
        if (player->aux_motion >= 0) {
            njPushMatrixEx();
            njMultiMatrix(0, MATRIX_ARG(player->joint_matrix));
            njSetTexture(player->aux_textures);
            draw_motion(
                player->aux_model,
                player->aux_motions
                    [player_aux_motion_choices[player->aux_motion].index],
                player->aux_frame, MESH_TOON);
            njPopMatrixEx();
        }
        njSetTexture(player->textures);
#if defined(DREAMCAST) && SHINE_SCENERY
        draw_body(player);
#else
        draw_motion(player->model, player->current_pose, 0, MESH_TOON);
#endif
    }
    if (depth < OVERLAY_DEPTH && player->overlay_model) {
        njControl3D(0);
#if defined(DREAMCAST) && SHINE_SCENERY
        draw_overlay(player);
#else
        draw_motion(player->overlay_model, player->current_pose, 0,
                    MESH_SHADOW);
#endif
    }
    if (player->stage_target) {
        if (!player->stage_target->stroke) {
            digit = (int)(player->stage_target->progress * 10.0F /
                          (float)STROKE_COMPLETE);
            njControl3D(NJD_CONTROL_3D_CNK_CONSTANT_ATTR);
            njSetConstantAttr(-1, NJD_FST_IA);
            digit = 9 - digit;
            njPushMatrixEx();
            njUnitRotPortion(0);
            njTranslate(0, 5.0F, -20.0F, 0);
            draw_player_digits(digit, 0xffc0c0c0);
            njPopMatrixEx();
            njPushMatrixEx();
            njTranslateEx(&player->stage_target->object->marker);
            njUnitRotPortion(0);
            njScale(0, 1.0F, -1.0F, -1.0F);
            njScale(0, player->stage_target->object->scale.x,
                    player->stage_target->object->scale.y,
                    player->stage_target->object->scale.z);
            draw_motion(player_effect_models[EFFECT_TARGET_MARKER],
                        player_effect_motions[EFFECT_TARGET_MARKER],
                        player->target_frame, MESH_SIMPLE);
            njPopMatrixEx();
        }
        njSetTexture(player->stage_target_textures);
        if (player->stage_target->model) {
            draw_motion(player->stage_target->model, player->current_pose, 0,
                        MESH_SIMPLE);
        }
    }
    /* the time the draw took, which nothing reads */
    syTmrCountToMicro(syTmrDiffCount(start, syTmrGetCount()));
}
