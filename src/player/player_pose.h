#ifndef JGR_PLAYER_POSE_H
#define JGR_PLAYER_POSE_H

#include "player/player.h"
#include "motion/mix.h"

/* 35 degrees of Player.heading_grade, up or down, from which POSE_SLOPE
 * eases to CLIP_COAST_STEEP alone */
enum { COAST_SLOPE_LIMIT = 6371 };

/* advance_action steps Player.motion_frame through clip id at the action's
 * speed, looping. copy_action samples clip id at motion_frame into
 * action_pose */
static inline void advance_action(Player *player, int id)
{
    advance_motion(player_motion(player, id), &player->motion_frame,
                   player_action(player, player->motion)->speed, 0);
}

static inline void copy_action(Player *player, int id)
{
    copy_motion_frame(player->model, player->action_pose, 0,
                      player_motion(player, id), player->motion_frame);
}

/* allocate the skater's eight pose buffers on its model. the current, action
 * and previous ones start at CLIP_INITIAL_POSE's first frame.
 * free_player_poses frees all eight */
void allocate_player_poses(Player *player);
void free_player_poses(Player *player);

/* update_player_motion builds Player.current_pose for the tick. it blends the
 * action's pose from the last action's, then layers the spray and the
 * overlays. it then turns body_angles toward the skater's angles and sets the
 * task's matrix from them. last it picks the model set and starts or stops
 * the loop sounds. update_player_points then places Player.points and the
 * body by current_pose */
void update_player_motion(Player *player);
void update_player_points(Player *player);

/* player_motion_yaw_offset is the yaw choose_graffiti_motion adds to the
 * heading, always 0. player_staggered_back is whether the action has
 * ACTION_STAGGER_BACK */
int player_motion_yaw_offset(Player *player);
int player_staggered_back(Player *player);

/* random_grind_group picks one of the GRIND_GROUP_COUNT groups at random.
 * grind_action_base is the first action of Player.grind_group */
int random_grind_group(Player *player);
int grind_action_base(Player *player);

/* pick one of a pair of actions at random, and award the trick of the same
 * index */
int random_air_action(Player *player);
int random_surface_trick(Player *player);
int random_double_air(Player *player);

/* the spray clip for Player.target_center, as the skater faces it. a target
 * below 5 decimetres or above 20 takes CLIP_SPRAY_LOW or CLIP_SPRAY_HIGH. one
 * of those more than a quarter turn around and 5 away takes a back clip
 * instead. any other takes the forward clip within 60 degrees, and a side
 * clip within 120. past that it takes a back clip */
int choose_graffiti_motion(Player *player);
/* set Player.recenter_view and training_recenter when L is pressed */
void request_camera_recenter(Player *player);
/* step Player.aux_frame through Player.aux_motion's clip. a changed
 * aux_motion restarts the frame at 0, and a negative one steps nothing */
void advance_player_aux_motion(Player *player);

/* start_player_overlay layers clip motion over the pose from frame 0 for the
 * given number of ticks. the layer fades in over a fifth of a second, and out
 * once those ticks run out. clear_player_overlay drops a running overlay at
 * once. without force it drops only CLIP_HIT_TRAIL */
void start_player_overlay(Player *player, int motion, int ticks);
void clear_player_overlay(Player *player, int force);

/* the steps of POSE_PLAY, POSE_TRANSITION and POSE_CLAMPED. step_action_pose
 * loops the action's clip. step_transition_pose plays it, and once a
 * clamped clip ends, blends into next_motion's clip and plays that.
 * step_clamped_pose plays it from full weight, holds its last frame and sets
 * Player.motion_done there */
void step_action_pose(Player *player);
void step_transition_pose(Player *player);
void step_clamped_pose(Player *player);

/* the steps of POSE_STANCE and POSE_COAST_STEEP, which loop CLIP_STANCE and
 * CLIP_COAST_STEEP. while Player.alternate_tricks is set they loop
 * CLIP_STANCE_ALT and CLIP_COAST_ALT. step_stance_pose samples the frame
 * before it advances, and step_coast_steep_pose after */
void step_stance_pose(Player *player);
void step_coast_steep_pose(Player *player);

/* the strides of POSE_SKATE and POSE_SPRINT, each mixed from the skating
 * clips by speed, with the lean. build_skate_pose builds extra_poses[1], and
 * build_sprint_pose extra_poses[2] with CLIP_BOOST by speed_pose_weight.
 * update_player_motion mixes the two by motion_weight */
void build_skate_pose(Player *player);
void build_sprint_pose(Player *player);

/* the steps of POSE_SLOPE, POSE_SURFACE_TURN and POSE_SURFACE_STRIDE.
 * step_slope_pose eases from CLIP_COAST_FLAT to CLIP_COAST_STEEP as the grade
 * grows, or loops CLIP_COAST_ALT under alternate_tricks. step_turn_pose turns
 * from CLIP_SKATE_SLOW to CLIP_SURFACE_TURN as the heading turns from 90 to 150
 * degrees off the surface's. step_surface_stride_pose loops
 * CLIP_SURFACE_STRIDE. those two step faster with speed above 5 km/h */
void step_slope_pose(Player *player);
void step_turn_pose(Player *player);
void step_surface_stride_pose(Player *player);

#endif
