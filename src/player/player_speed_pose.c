#include "player/player_pose.h"
#include "player/player_skate_pose.h"

static inline void copy_lean_pair(Player *player, int negative, int positive)
{
    Motion *motion = player_motion(player, negative);
    float frame = player->motion_frame;
    unsigned model_offset = OFFSET(model);
    copy_motion_frame(MEMBER(Model *, model_offset), player->overlay_pose, 0,
                      motion, frame);
    COPY_POSE(player->extra_poses[0], positive);
}

static inline void blend_lean_pair(Player *player, float weight)
{
    float frame = player->motion_frame;
    Motion *first = player_motion(player, CLIP_LEAN_NEGATIVE);
    Motion *second = player_motion(player, CLIP_LEAN_NEGATIVE_FAST);
    unsigned model_offset = OFFSET(model);

    bake_mix(MEMBER(Model *, model_offset), player->overlay_pose, 0, first,
             frame, second, frame, weight);
    frame = player->motion_frame;
    bake_mix(player->model, player->extra_poses[0], 0,
             player_motion(player, CLIP_LEAN_POSITIVE), frame,
             player_motion(player, CLIP_LEAN_POSITIVE_FAST), frame, weight);
}

void build_skate_pose(Player *player)
{
    int low, high;
    float speed, weight;

    if (player->alternate_tricks) {
        COPY_POSE(player->extra_poses[1], CLIP_SKATE_ALT);
    } else {
        speed = player->speed;
        if (speed < SPEED_10) {
            copy_lean_pair(player, CLIP_LEAN_NEGATIVE, CLIP_LEAN_POSITIVE);
        } else if (speed < SPEED_20) {
            weight = (speed + -SPEED_10) / (SPEED_20 - SPEED_10);
            blend_lean_pair(player, weight);
        } else {
            copy_lean_pair(player, CLIP_LEAN_NEGATIVE_FAST,
                           CLIP_LEAN_POSITIVE_FAST);
        }

        speed = player->speed;
        if (speed < SPEED_5) {
            high = low = CLIP_SKATE_SLOW;
            weight = 0;
        } else if (speed < SPEED_10) {
            low = CLIP_SKATE_SLOW;
            high = CLIP_SKATE_MEDIUM;
            weight = (speed + -SPEED_5) / (SPEED_10 - SPEED_5);
        } else if (speed < SPEED_20) {
            low = CLIP_SKATE_MEDIUM;
            high = CLIP_SKATE_FAST;
            weight = (speed + -SPEED_10) / (SPEED_20 - SPEED_10);
        } else if (speed < SPEED_25) {
            low = CLIP_SKATE_FAST;
            high = CLIP_SKATE_TOP;
            weight = (speed + -SPEED_20) / (SPEED_25 - SPEED_20);
        } else {
            high = low = CLIP_SKATE_TOP;
            weight = 0;
        }

        {
            float frame = player->motion_frame;
            Motion *first = player_motion(player, low);
            Motion *second = player_motion(player, high);
            unsigned model_offset = OFFSET(model);
            unsigned out_offset = OFFSET(extra_poses[1]);
            bake_mix(MEMBER(Model *, model_offset),
                     MEMBER(Motion *, out_offset), 0, first, frame, second,
                     frame, weight);
        }
        mix_lean(player, 1);
    }
    player->action_motion = -1;
    player->action_motion_flags = PLAYER_MOTION_RIBBON;
}
