#include "timing.h"
#include "player/player_pose.h"
#include "draw/matrix.h"
#include "motion/angles.h"
#include "player/player.h"
#include "player/player_pose_call.h"
#include "player/player_sound.h"
#include "motion/bake.h"
#include "collision/model.h"
#include "system/member_offset.h"

#define OFFSET(member) MEMBER_OFFSET(Player, member)
#define MEMBER(type, offset) (*(type *)((char *)player + (offset)))
#define ABS(x) ((x) < 0 ? -(x) : (x))
#define FADE_IN(weight)                                                        \
    do {                                                                       \
        (weight) += 1.0F / (0.2F * GAME_TICKS_PER_SECOND);                     \
        if ((weight) > 1)                                                      \
            (weight) = 1;                                                      \
    } while (0)
#define FADE_OUT(weight)                                                       \
    do {                                                                       \
        (weight) -= 1.0F / (0.2F * GAME_TICKS_PER_SECOND);                     \
        if ((weight) < 0)                                                      \
            (weight) = 0;                                                      \
    } while (0)

/* the most body_angles.y turns toward the heading a tick */
enum { BODY_YAW_STEP = 10 * ANGLE_FULL_TURN / 360 };

/* the sets MODEL_SET picks from: one to skate with, and one to spray with */
enum { SKATE_MODELS, SPRAY_MODELS };

#ifdef __MWERKS__
#pragma opt_common_subs off
#pragma opt_propagation off
#endif

/* add previous_pose's root yaw and turn to the heading, and set body_angles.y
 * to the sum. the root yaw becomes turn. a pose without rotation keys is left
 * alone */
static inline void apply_pose_rotation(Player *player, int turn)
{
    ShortAngles *angle = player->previous_pose->tracks->rotations;
    if (angle) {
        player->body_angles.y = player->angle = player->angle + angle->y + turn;
        angle->y = turn;
    }
}

DEFINE_MOTION_FRAME(read_overlay_frame, Player, overlay_frame)
DEFINE_MOTION_FRAME(read_extra_frame, Player, extra_frame)

/* each returns one float field of Player. CodeWarrior's arm loads the
 * field's offset into R3 with MOV.L, and copies base through R2 to owner. it
 * then reads the float at owner plus that offset */
#ifdef __MWERKS__
/* clang-format off */
#define DEFINE_WEIGHT(name, field)                                                  \
    static inline float name(register Player *base)                                 \
    {                                                                               \
        enum { displacement = OFFSET(field) };                                      \
        register Player *owner;                                                     \
        register int offset;                                                        \
        asm { MOV.L displacement, R3 }                                              \
        asm { MOV R3, offset }                                                      \
        asm { MOV base, R2 }                                                        \
        asm { MOV R2, owner }                                                       \
        return *(float *)((char *)owner + offset);                                  \
    }
/* clang-format on */
#else
#define DEFINE_WEIGHT(name, field)                                             \
    static inline float name(Player *player)                                   \
    {                                                                          \
        return player->field;                                                  \
    }
#endif

DEFINE_WEIGHT(read_overlay_weight, overlay_weight)
DEFINE_WEIGHT(read_extra_weight, extra_weight)

/* copy current_pose to overlay_pose, layer clip id's frame onto it, and mix
 * that back into current_pose by weight */
#define OVERLAY(id, frame, weight)                                             \
    do {                                                                       \
        unsigned current_offset;                                               \
        unsigned model_offset = OFFSET(model);                                 \
        unsigned overlay_offset = OFFSET(overlay_pose);                        \
        Motion *pose;                                                          \
        copy_motion_frame(                                                     \
            MEMBER(Model *, model_offset), MEMBER(Motion *, overlay_offset),   \
            0, MEMBER(Motion *, (current_offset = OFFSET(current_pose))), 0);  \
        pose = player->overlay_pose;                                           \
        LAYER_PLAYER_POSE(player, pose, player_motion(player, (id)), (frame)); \
        pose = player->current_pose;                                           \
        MIX_PLAYER_POSE(player, pose, pose, 0, player->overlay_pose, 0,        \
                        (weight), pop_argument);                               \
    } while (0)

#define MODEL_SET(i)                                                           \
    do {                                                                       \
        player->model = player->model_sets[i];                                 \
        player->far_model = player->far_model_sets[i];                         \
        player->textures = player->texture_sets[i];                            \
        player->far_textures = player->far_texture_sets[i];                    \
        player->collision_model->shape = player->collision_sets[i];            \
    } while (0)

/* run advance. if either foot's byte of track turns from 0 to 1 across it,
 * play one footfall. left, right and next_left are the caller's */
#define SOUND_EDGES(track, advance)                                            \
    do {                                                                       \
        unsigned char next_right;                                              \
        int frame = (int)player->motion_frame;                                 \
        left = (track)[0][frame];                                              \
        right = (track)[1][frame];                                             \
        advance;                                                               \
        frame = (int)player->motion_frame;                                     \
        next_left = (track)[0][frame];                                         \
        next_right = (track)[1][frame];                                        \
        if ((!left && next_left == 1) || (!right && next_right == 1))          \
            play_player_surface(player);                                       \
    } while (0)

void update_player_motion(Player *player)
{
    unsigned char left, right, next_left;
    int keep_frame, previous;
    unsigned angle_offset;
    float blend;
    float speed;

    player->motion_progress = 0;
    player->inverse_motion_frames = 0;
    if (player->previous_action != player->motion) {
        unsigned previous_pose = OFFSET(previous_pose);

        copy_motion_frame(player->model, MEMBER(Motion *, previous_pose), 0,
                          player->current_pose, 0);
        if ((player_action(player, player->previous_action)->flags &
             ACTION_KEEP_FRAME) &&
            player->motion == ACTION_QUICK_TURN) {
            keep_frame = 1;
        } else {
            keep_frame = 0;
        }

        switch (player->state) {
        case PLAYER_STATE_STAGE_CLEAR:
        /* @bug these two cases are actions, but the switch is on a
         * PlayerState, which never reaches 19 or 20. a skater in
         * PLAYER_STATE_FINISH, whose actions they are, takes the default arm */
        case ACTION_TIME_UP:
        case ACTION_DEFEAT:
            break;
        default:
            if ((player_action(player, player->previous_action)->flags &
                 ACTION_RESET_POSE_ON_EXIT) &&
                !keep_frame &&
                player_action(player, player->motion)->mode != POSE_CLAMPED) {
                if (player->alternate_tricks) {
                    apply_pose_rotation(player, ANGLE_HALF_TURN);
                } else {
                    apply_pose_rotation(player, 0);
                }
            }
            if (player_action(player, player->motion)->flags &
                ACTION_REVERSE_SPEED) {
                apply_pose_rotation(player, 0);
                player->speed *= -1.0F;
                player->acceleration *= -1.0F;
            }
        }

        player->blend_step = player_action(player, player->motion)->blend_step;
        previous = player->previous_action;
        /* a switch between ACTION_SKATE and ACTION_SPRINT keeps motion_frame
         * and skips the blend from the last action */
        if ((previous == ACTION_SKATE && player->motion == ACTION_SPRINT) ||
            (previous == ACTION_SPRINT && player->motion == ACTION_SKATE)) {
            player->blend_step = 1;
#ifdef JGR_PAL50
        } else if (player->motion >= 124 && player->motion <= 127 &&
                   previous >= 109 && previous <= 112) {
            player->blend_step = 1;
#endif
        } else {
            if (!keep_frame) {
                player->motion_frame = 0;
            }
            if (player->motion == ACTION_SPRINT) {
                player->motion_weight = 1;
            }
            if (player->motion == ACTION_SKATE) {
                player->motion_weight = 0;
            }
        }
        player->transition_phase = POSE_FIRST;
        if (player->motion == ACTION_COAST) {
            int grade = ABS(player->heading_grade);
            if (grade < COAST_SLOPE_LIMIT) {
                player->slope_pose_weight = grade / (float)COAST_SLOPE_LIMIT;
            } else {
                player->slope_pose_weight = 1;
            }
        }
        if (player->motion != ACTION_SPIN_JUMP) {
            if (player_action(player, player->previous_action)->flags &
                ACTION_ALT_TRICKS_ON_EXIT) {
                player->alternate_tricks = 1;
            } else if (player_action(player, player->previous_action)->flags &
                       ACTION_NORMAL_TRICKS_ON_EXIT) {
                player->alternate_tricks = 0;
            }
            if (player_action(player, player->motion)->flags &
                ACTION_ALT_TRICKS_ON_ENTER) {
                player->alternate_tricks = 1;
            } else if (player_action(player, player->motion)->flags &
                       ACTION_NORMAL_TRICKS_ON_ENTER) {
                player->alternate_tricks = 0;
            }
        }
    }

    player->motion_done = 0;
    switch (player_action(player, player->motion)->mode) {
    case POSE_PLAY:
        step_action_pose(player);
        break;
    case POSE_SLOPE:
        step_slope_pose(player);
        break;
    case POSE_SKATE:
    case POSE_SPRINT:
        if (player->boost_timer) {
            FADE_IN(player->speed_pose_weight);
        } else {
            FADE_OUT(player->speed_pose_weight);
        }
        build_skate_pose(player);
        build_sprint_pose(player);
        {
            unsigned weight_offset = OFFSET(motion_weight);
            MIX_PLAYER_POSE(player, player->action_pose, player->extra_poses[1],
                            0, player->extra_poses[2], 0,
                            MEMBER(float, weight_offset), pop_argument);
        }

        if (player_action(player, player->motion)->mode == POSE_SKATE) {
            FADE_OUT(player->motion_weight);
            speed = player->turn_motion_rate *
                    player_action(player, player->motion)->speed;
        } else {
            float lean;
            FADE_IN(player->motion_weight);
            lean = player->lean;
            if (ABS(lean) < 0.1F) {
                speed = player->turn_motion_rate *
                        player_action(player, player->motion)->speed;
            } else {
                speed = (ABS(lean) + 1.0F) *
                        player_action(player, player->motion)->speed;
            }
        }

        if (player->boost_timer) {
            speed = 1.3F * (float)MOTION_STEP;
        } else {
            if (count_player_attackers(player)) {
                speed = 2.0F * MOTION_STEP;
            }
            if (speed > 2.0F * MOTION_STEP) {
                speed = 2.0F * MOTION_STEP;
            }
        }
        SOUND_EDGES(player_frame_tracks,
                    advance_motion(player_motion(player, CLIP_SKATE_SLOW),
                                   &player->motion_frame, speed, MOTION_LOOP));
        break;
    case POSE_STANCE:
        step_stance_pose(player);
        break;
    case POSE_COAST_STEEP:
        step_coast_steep_pose(player);
        break;
    case POSE_SURFACE_TURN:
        SOUND_EDGES(player_frame_tracks_alt, step_turn_pose(player));
        break;
    case POSE_SURFACE_STRIDE: {
        unsigned char before = player_frame_track[(int)player->motion_frame];
        unsigned char after;
        step_surface_stride_pose(player);
        after = player_frame_track[(int)player->motion_frame];
        if (!before && after == 1) {
            play_player_surface(player);
        }
        break;
    }
    case POSE_CLAMPED:
        step_clamped_pose(player);
        break;
    case POSE_TRANSITION:
        step_transition_pose(player);
        break;
    }

    blend = player->blend_step;
    if (blend < 1.0F) {
        bake_mix(player->model, player->current_pose, 0, player->previous_pose,
                 0, player->action_pose, 0, blend);
        player->blend_step += player_action(player, player->motion)->blend_step;
    } else {
        Motion *action = player->action_pose;
        bake_mix(player->model, player->current_pose, 0, action, 0, action, 0,
                 0);
    }

    if (!player->overlay_locked) {
        if (player->spraying) {
            unsigned pos;
            Motion *pose = player->current_pose;
            Motion *other = player_motion(player, player->spray_motion);
            pos = OFFSET(spray_frame);
            LAYER_PLAYER_POSE(player, pose, other, MEMBER(float, pos));
            if (advance_motion(player_motion(player, player->spray_motion),
                               &player->spray_frame, MOTION_STEP,
                               MOTION_CLAMP)) {
                player->spraying = 0;
            }
        }
        if (player->overlay_ticks > 0) {
            FADE_IN(player->overlay_weight);
            player->overlay_ticks--;
        } else if (player->overlay_weight > 0) {
            FADE_OUT(player->overlay_weight);
        }
        if (player->overlay_weight > 0) {
            if (!player_motion_clamp(player->overlay_motion)) {
                advance_motion(player_motion(player, player->overlay_motion),
                               &player->overlay_frame, MOTION_STEP,
                               MOTION_LOOP);
            } else {
                advance_motion(player_motion(player, player->overlay_motion),
                               &player->overlay_frame, MOTION_STEP,
                               MOTION_CLAMP);
            }
            OVERLAY(player->overlay_motion, read_overlay_frame(player),
                    read_overlay_weight(player));
        }
        if (count_player_attackers(player)) {
            FADE_IN(player->extra_weight);
        } else {
            FADE_OUT(player->extra_weight);
        }
        if (player->extra_weight > 0) {
            advance_motion(player_motion(player, CLIP_HELD),
                           &player->extra_frame, MOTION_STEP, MOTION_LOOP);
            OVERLAY(CLIP_HELD, read_extra_frame(player),
                    read_extra_weight(player));
        }
    }

    player->previous_action = player->motion;
    angle_offset = OFFSET(body_angles.x);
    player->body_angles.x = approach_angle(
        player->body_angles.x, player->angle_x,
        (angle_delta(MEMBER(int, angle_offset), player->angle_x) < 0
             ? -angle_delta(player->body_angles.x, player->angle_x)
             : angle_delta(player->body_angles.x, player->angle_x)) /
            5);
    angle_offset = OFFSET(body_angles.y);
    player->body_angles.y =
        approach_angle(MEMBER(int, angle_offset), player->angle, BODY_YAW_STEP);
    angle_offset = OFFSET(body_angles.z);
    player->body_angles.z = approach_angle(
        player->body_angles.z, player->angle_z,
        (angle_delta(MEMBER(int, angle_offset), player->angle_z) < 0
             ? -angle_delta(player->body_angles.z, player->angle_z)
             : angle_delta(player->body_angles.z, player->angle_z)) /
            5);
    njPushMatrixEx();
    njTranslateEx(&player->position);
    rotate_x(player->body_angles.x);
    rotate_z(player->body_angles.z);
    rotate_y(player->body_angles.y + ANGLE_HALF_TURN);
    player->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(player->task.matrix));
    njPopMatrixEx();

    if (player->view_action == PLAYER_VIEW_GRAFFITI || player->spraying) {
        MODEL_SET(SPRAY_MODELS);
    } else {
        MODEL_SET(SKATE_MODELS);
    }

    if (player->action_motion_flags & PLAYER_MOTION_GRIND) {
        if (!player->grind_loop_sound) {
            player->grind_loop_sound = (Task *)start_grind_loop(player);
        }
    } else if (player->grind_loop_sound) {
        delete_task(player->grind_loop_sound);
        player->grind_loop_sound = 0;
    }
    if ((player->action_motion_flags & PLAYER_MOTION_SPRAY) ||
        player->spraying) {
        if (!player->spray_loop_sound) {
            player->spray_loop_sound = (Task *)start_spray_loop(player);
        }
    } else if (player->spray_loop_sound) {
        delete_task(player->spray_loop_sound);
        player->spray_loop_sound = 0;
    }
}
