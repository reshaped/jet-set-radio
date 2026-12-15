#ifndef JGR_PLAYER_SKATE_POSE_H
#define JGR_PLAYER_SKATE_POSE_H

#include "timing.h"
#include "player/player_pose_call.h"
#include "system/member_offset.h"

/* SPEED_N is N km/h, in Player.speed's units */
#define SPEED_5 ((float)SPEED_KMH(5))
#define SPEED_10 ((float)SPEED_KMH(10))
#define SPEED_20 ((float)SPEED_KMH(20))
#define SPEED_25 ((float)SPEED_KMH(25))

/* MEMBER(type, OFFSET(m)) is player->m, read through its byte offset. its
 * callers keep the offset in an unsigned local before the read. a plain
 * player->m would name the field instead. COPY_POSE copies clip id's pose at
 * Player.motion_frame into out. both use the caller's player */
#define OFFSET(m) MEMBER_OFFSET(Player, m)
#define MEMBER(type, off) (*(type *)((char *)player + (off)))
#define COPY_POSE(out, id)                                                     \
    copy_motion_frame(player->model, (out), 0, player_motion(player, (id)),    \
                      player->motion_frame)

#ifdef __MWERKS__
#pragma opt_common_subs off
#pragma opt_propagation off
#endif

DEFINE_MOTION_FRAME(read_motion_frame, Player, motion_frame)

/* mix CLIP_BOOST into extra_poses[2] by Player.speed_pose_weight. then mix
 * extra_poses[slot] toward a lean pose by the size of Player.lean. a positive
 * lean takes extra_poses[0], and a negative one overlay_pose */
static inline void mix_lean(Player *player, int slot)
{
    float boost = player->speed_pose_weight;
    float lean;
    Motion *out;

    if (boost > 0) {
        /* @bug the boost goes to extra_poses[2] whatever slot is. so
         * build_skate_pose's call mixes it into a pose that build_sprint_pose
         * then builds afresh */
        out = player->extra_poses[2];
        MIX_PLAYER_POSE(player, out, out, 0, player_motion(player, CLIP_BOOST),
                        read_motion_frame(player), boost, pop_motion);
    }

    lean = player->lean;
    if (lean >= 0) {
        out = player->extra_poses[slot];
        bake_mix(player->model, out, 0, out, 0, player->extra_poses[0], 0,
                 lean);
    } else {
        out = player->extra_poses[slot];
        bake_mix(player->model, out, 0, out, 0, player->overlay_pose, 0, -lean);
    }
}

#endif
