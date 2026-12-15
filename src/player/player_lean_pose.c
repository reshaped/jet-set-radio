#include "player/player_pose.h"
#include "player/player_skate_pose.h"

static inline void copy_fast_lean(Player *player)
{
    Motion *motion = player_motion(player, CLIP_LEAN_NEGATIVE_FAST);
    float frame = player->motion_frame;
    unsigned model_offset = OFFSET(model);
    unsigned out_offset = OFFSET(overlay_pose);
    copy_motion_frame(MEMBER(Model *, model_offset),
                      MEMBER(Motion *, out_offset), 0, motion, frame);

    motion = player_motion(player, CLIP_LEAN_POSITIVE_FAST);
    frame = player->motion_frame;
    out_offset = OFFSET(extra_poses[0]);
    copy_motion_frame(player->model, MEMBER(Motion *, out_offset), 0, motion,
                      frame);
}

void build_sprint_pose(Player *player)
{
    int low, high;
    float speed, weight;

    if (player->alternate_tricks) {
        COPY_POSE(player->extra_poses[2], CLIP_SKATE_ALT);
    } else {
        copy_fast_lean(player);
        speed = player->speed;
        if (speed < SPEED_10) {
            high = low = CLIP_SKATE_FAST;
            weight = 0;
        } else if (speed < SPEED_25) {
            low = CLIP_SKATE_FAST;
            high = CLIP_SKATE_TOP;
            weight = (speed + -SPEED_10) / (SPEED_25 - SPEED_10);
        } else {
            high = low = CLIP_SKATE_TOP;
            weight = 0;
        }
        {
            float frame = player->motion_frame;
            Motion *first = player_motion(player, low);
            Motion *second = player_motion(player, high);
            unsigned out_offset = OFFSET(extra_poses[2]);
            bake_mix(player->model, MEMBER(Motion *, out_offset), 0, first,
                     frame, second, frame, weight);
        }
        mix_lean(player, 2);
    }
    player->action_motion = -1;
    player->action_motion_flags = PLAYER_MOTION_RIBBON;
}
