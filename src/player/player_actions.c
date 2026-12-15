#include "stages/stage_cells.h"
#include "player/player_hits.h"
#include "player/graffiti_gestures.h"
#include "graffiti/graffiti_prompt.h"

GraffitiGesture graffiti_gestures[11] = {
#include "content/graffiti_gestures.inc"
};

GraffitiSequence graffiti_sequences[GRAFFITI_TYPES][SEQUENCES_PER_TYPE] = {
#include "content/graffiti_sequences.inc"
};

/* the action for each bit of a gesture's motion mask, by bit number */
static int graffiti_action_ids[11] = {
#include "content/graffiti_action_ids.inc"
};
static int alternate_graffiti_action_ids[11] = {
#include "content/alternate_graffiti_action_ids.inc"
};

int *player_graffiti_motions[] = {graffiti_action_ids,
                                  graffiti_action_ids,
                                  graffiti_action_ids,
                                  graffiti_action_ids,
                                  graffiti_action_ids,
                                  graffiti_action_ids,
                                  graffiti_action_ids,
                                  graffiti_action_ids,
                                  graffiti_action_ids,
                                  graffiti_action_ids,
                                  graffiti_action_ids,
                                  alternate_graffiti_action_ids,
                                  alternate_graffiti_action_ids,
                                  alternate_graffiti_action_ids,
                                  graffiti_action_ids,
                                  graffiti_action_ids,
                                  graffiti_action_ids};

unsigned graffiti_motion_masks[11] = {
#include "content/graffiti_motion_masks.inc"
};
int graffiti_motion_choices[4] = {
#include "content/graffiti_motion_choices.inc"
};
int graffiti_motion_choices_alt[4] = {
#include "content/graffiti_motion_choices_alt.inc"
};

#define HITS(prefix)                                                           \
    {0,                                                                        \
     0,                                                                        \
     prefix##contact,                                                          \
     prefix##contact,                                                          \
     prefix##contact,                                                          \
     prefix##heavy,                                                            \
     prefix##sequence,                                                         \
     prefix##blast,                                                            \
     prefix##trail,                                                            \
     prefix##knockdown,                                                        \
     prefix##trio}

HitHandler graffiti_hits[] = HITS(player_ground_hit_);
HitHandler player_ground_hits[] = HITS(player_ground_hit_);
PlayerMove player_ground_moves[] = {
    player_leave_ground, player_leave_ground, player_leave_ground,
    player_leave_ground, player_leave_ground, player_leave_ground,
    player_leave_ground, player_leave_ground, player_turn_ground,
    player_stop_ground,  player_stop_ground,  player_stop_ground,
    player_stop_ground,  player_stop_ground,  player_stop_ground,
    player_stop_ground,  player_stop_ground,  player_stop_ground,
    player_leave_ground, player_turn_ground};

HitHandler player_air_hits[] = HITS(player_air_hit_);
PlayerMove player_air_moves[] = {
    player_fall_air, player_fall_air, player_fall_air, player_fall_air,
    player_damp_air, player_damp_air, player_damp_air, player_damp_air,
    player_land_air, player_land_air, player_land_air, player_land_air,
    player_land_air, player_land_air, player_land_air, player_land_air,
    player_land_air, player_land_air, player_fall_air, player_fall_air};

int target_anchor_cell_counts[] = {STAGE1_CELL_COUNT, STAGE2_CELL_COUNT,
                                   STAGE3_CELL_COUNT, 0};

/* update_player_motion plays a surface sound when a track's byte goes from 0 to
 * 1 over a tick */
unsigned char player_frame_tracks[2][28] = {
#include "content/player_frame_tracks.inc"
};
unsigned char player_frame_tracks_alt[2][28] = {
#include "content/player_frame_tracks_alt.inc"
};
unsigned char player_frame_track[28] = {
#include "content/player_frame_track.inc"
};

Vec3 player_ease_out[11] = {
#include "content/player_ease_out.inc"
};
Vec3 player_ease_in[11] = {
#include "content/player_ease_in.inc"
};
unsigned player_ease_reserved = 0;

Vec3 graffiti_prompt_positions[3][3] = {
#include "content/graffiti_prompt_positions.inc"
};
unsigned graffiti_prompt_reserved = 0;
