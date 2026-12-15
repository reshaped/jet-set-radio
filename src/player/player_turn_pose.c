#include "timing.h"
#include "motion/angles.h"
#include "player/player_pose.h"

#pragma opt_common_subs off

/* between a quarter turn and TURN_BLEND_END off surface_heading,
 * step_turn_pose blends CLIP_SKATE_SLOW into CLIP_SURFACE_TURN.
 * TURN_BLEND_SPAN is the 60 degrees between those two angles */
enum { TURN_BLEND_END = 5 * ANGLE_FULL_TURN / 12 };
#define TURN_BLEND_SPAN ((float)(TURN_BLEND_END - ANGLE_QUARTER_TURN))

static inline float surface_pose_speed(Player *player)
{
    float speed = player->speed;
    if (speed < SPEED_KMH(5)) {
        return MOTION_STEP;
    }
    return speed * MOTION_STEP / SPEED_KMH(5);
}

void step_turn_pose(Player *player)
{
    int angle = angle_delta(player->angle, player->surface_heading) < 0
                    ? -angle_delta(player->angle, player->surface_heading)
                    : angle_delta(player->angle, player->surface_heading);
    float speed = surface_pose_speed(player);

    if (angle < ANGLE_QUARTER_TURN) {
        copy_action(player, CLIP_SKATE_SLOW);
    } else if (angle < TURN_BLEND_END) {
#if defined(JGR_PAL50) && defined(__MWERKS__)
        /* the blend of the #else arm, as the PAL50 original spells it. the
         * weight, the frame and the two clips are the same */
        enum { minus_quarter = -ANGLE_QUARTER_TURN };
        register Player *owner;
        register int bias;
        Motion *(*motion)(Player *, int);
        int delta, id;
        float *current;
        float weight, frame;
        float span = TURN_BLEND_SPAN;

        /* clang-format off */
        asm { MOV.L minus_quarter, R2 }
        asm { MOV R2, bias }
        delta = angle + bias;
        asm { .set noreorder }
        asm { MOV R14, R2 }
        asm { MOV R2, owner }
        asm { .set reorder }
        weight = delta;
        id = CLIP_SKATE_SLOW;
        motion = player_motion;
        current = &owner->motion_frame;
        asm { .set noreorder }
        frame = *current;
        asm { .set reorder }
        /* clang-format on */
        weight /= span;
        bake_mix(player->model, player->action_pose, 0, motion(player, id),
                 frame, player_motion(player, CLIP_SURFACE_TURN), frame,
                 weight);
#else
        float weight = (angle - ANGLE_QUARTER_TURN) / TURN_BLEND_SPAN;
        float frame = player->motion_frame;
        bake_mix(player->model, player->action_pose, 0,
                 player_motion(player, CLIP_SKATE_SLOW), frame,
                 player_motion(player, CLIP_SURFACE_TURN), frame, weight);
#endif
    } else {
        copy_action(player, CLIP_SURFACE_TURN);
    }
    /* motion_frame loops over the skating clip's length, whichever clip is
     * shown */
    advance_motion(player_motion(player, CLIP_SKATE_SLOW),
                   &player->motion_frame, speed, MOTION_LOOP);
    player->action_motion = -1;
    player->action_motion_flags = 0;
}

void step_surface_stride_pose(Player *player)
{
    float speed = surface_pose_speed(player);

    copy_action(player, CLIP_SURFACE_STRIDE);
    advance_motion(player_motion(player, CLIP_SURFACE_STRIDE),
                   &player->motion_frame, speed, MOTION_LOOP);
    player->action_motion = -1;
    player->action_motion_flags = 0;
}

void step_clamped_pose(Player *player)
{
    int id;

    player->blend_step = 1;
    id = player_action(player, player->motion)->motion;
    copy_action(player, id);
    player->motion_progress =
        player->motion_frame / player_motion(player, id)->frames;
    player->motion_done = advance_motion(
        player_motion(player, id), &player->motion_frame,
        player_action(player, player->motion)->speed, MOTION_CLAMP);
    player->action_motion = id;
    player->action_motion_flags = player_motion_flags(id);
    if (player->action_motion_flags & PLAYER_MOTION_STROKE_PROGRESS) {
        player->inverse_motion_frames =
            1.0F / player_motion(player, id)->frames;
    }
}
