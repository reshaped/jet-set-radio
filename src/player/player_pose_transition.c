#include "player/player_pose.h"
#include "player/player_pose_call.h"

typedef struct {
    int keys;
    int *iparam;
    float *fparam;
} Spline;

void njBezierSpline(float *, float *, Spline *, float);

/* the points of player_ease_out and player_ease_in */
enum { EASE_POINTS = 11 };

#ifdef __MWERKS__
#pragma opt_common_subs off
#endif

void step_transition_pose(Player *player)
{
    Motion *from;
    Vec3 result;
    Spline spline;
    int count = EASE_POINTS;
    int first = player_action(player, player->motion)->motion;
    int next = player_action(player, player->motion)->next_motion;
    float weight;

    switch (player->transition_phase) {
    case POSE_FIRST:
        copy_action(player, first);
        player->motion_progress =
            player->motion_frame / player_motion(player, first)->frames;
        if (!player_motion_clamp(first)) {
            advance_action(player, first);
        } else if (advance_motion(player_motion(player, first),
                                  &player->motion_frame,
                                  player_action(player, player->motion)->speed,
                                  MOTION_CLAMP)) {
            if (next >= 0) {
                player->transition_frame = player->motion_frame;
                player->transition_weight =
                    player_action(player, player->motion)->transition_step;
                player->transition_phase = POSE_BLENDING;
                player->motion_frame = 0;
            } else {
                player->motion_done = 1;
            }
        }
        player->action_motion = first;
        player->action_motion_flags = player_motion_flags(first);
        break;
    case POSE_BLENDING:
        switch (player_action(player, player->motion)->transition) {
        case BLEND_LINEAR:
            weight = player->transition_weight;
            break;
        case BLEND_EASE_OUT:
            spline.iparam = &count;
            njBezierSpline(&player_ease_out[0].x, &result.x, &spline,
                           player->transition_weight);
            weight = result.x;
            break;
        case BLEND_EASE_IN:
            spline.iparam = &count;
            njBezierSpline(&player_ease_in[0].x, &result.x, &spline,
                           player->transition_weight);
            weight = result.x;
            break;
#ifndef __MWERKS__
        /* the port returns here rather than mix by an unset weight.
         * PoseBlendCurve has no other curve */
        default:
            return;
#endif
        }
        from = player_motion(player, first);
        MIX_PLAYER_POSE(player, player->action_pose, from,
                        player->transition_frame, player_motion(player, next),
                        0, weight, pop_argument);
        player->action_motion_flags = player_motion_flags(first);
        player->transition_weight +=
            player_action(player, player->motion)->transition_step;
        if (player->transition_weight >= 1) {
            player->transition_phase = POSE_NEXT;
            player->transition_weight = 1;
        }
        player->action_motion = next;
        player->action_motion_flags = player_motion_flags(next);
        break;
    case POSE_NEXT:
        copy_action(player, next);
        if (!player_motion_clamp(next)) {
            advance_action(player, next);
        } else {
            player->motion_done = advance_motion(
                player_motion(player, next), &player->motion_frame,
                player_action(player, player->motion)->speed, MOTION_CLAMP);
        }
        player->action_motion = next;
        player->action_motion_flags = player_motion_flags(next);
        break;
    }
}
