#include "player/player_pose.h"
#include "player/player_pose_call.h"

#define ABS(x) ((x) < 0 ? -(x) : (x))
#define SLOPE_STEP 0.06F

#ifdef __MWERKS__
#pragma opt_common_subs off
#endif

void step_slope_pose(Player *player)
{
    if (player->alternate_tricks) {
        advance_action(player, CLIP_COAST_ALT);
        copy_action(player, CLIP_COAST_ALT);
    } else {
        int grade = ABS(player->heading_grade);
        float weight, frame;
        Motion *first, *second;

        if (grade < COAST_SLOPE_LIMIT) {
            weight = grade / (float)COAST_SLOPE_LIMIT;
        } else {
            weight = 1;
        }
        if (player->slope_pose_weight < weight) {
            player->slope_pose_weight += SLOPE_STEP;
        }
        if (player->slope_pose_weight > weight) {
            player->slope_pose_weight -= SLOPE_STEP;
        }
        if (ABS(player->slope_pose_weight - weight) <= SLOPE_STEP) {
            player->slope_pose_weight = weight;
        }

        advance_action(player, CLIP_COAST_FLAT);
        frame = player->motion_frame;
        first = player_motion(player, CLIP_COAST_FLAT);
        second = player_motion(player, CLIP_COAST_STEEP);
        MIX_PLAYER_POSE(player, player->action_pose, first, frame, second,
                        frame, player->slope_pose_weight, pop_motion);
    }
    player->action_motion_flags = 0;
}
