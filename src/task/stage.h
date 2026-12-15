#ifndef JGR_STAGE_H
#define JGR_STAGE_H

#include "motion/motion.h"
#include "task/transition.h"

enum StageGroup {
    STAGE_SHIBUYA,
    STAGE_KOGANE,
    STAGE_BENTEN,
    STAGE_FINAL,
    STAGE_BANTAM,
    STAGE_GRIND_SQUARE,
    STAGE_EXTRA,
    STAGE_GROUP_COUNT
};

/* indexes into Shibuya's row of stage_groups */
enum { SHIBUYA_TUTORIAL = 4, SHIBUYA_INTRO = 10 };

enum PlayState {
    PLAY_STORY = 0,
    PLAY_JET_GRAFFITI = 1,
    PLAY_JET_TECHNIQUE = 2,
    PLAY_GANG_CHASE = 3,
    PLAY_TRICK_TRIAL = 4,
    PLAY_RACE = 5,
    PLAY_PREVIEW = 6,
    PLAY_UNUSED_7 = 7,
    PLAY_JET_CRUSH = 8,
    PLAY_SLOTS = 9
};

enum StageFlags {
    /* no health meter, and no health lost to damage_player */
    STAGE_NO_HEALTH = 2,
    STAGE_HIDE_TRICK_HUD = 4,
    STAGE_HIDE_TIMER_HUD = 8,
    STAGE_HIDE_GRAFFITI_HUD = 16,
    STAGE_LETTERBOX = 0x20,
    STAGE_ALLOW_SKIP = 0x8000
};

/* a script of one step and its TRANSITION_END */
typedef TransitionStep StagePair[2];
/* the scripts that load a mission's data, stage_groups[group][index] for a
 * StageGroup and a mission's index in it. the record a script loads names
 * the script of its object set, stage_variants[stage_variant()] */
extern StagePair *stage_groups[STAGE_GROUP_COUNT];
extern StagePair stage_variants[64];
/* the scripts that load a skater, by SKATER_ ID. skater_base_steps loads
 * that skater's player_loads row and the effects, but SKATER_STAND_IN's loads
 * SKATER_BEAT's row. skater_steps loads two sound banks as well */
extern TransitionStep skater_steps[17][5];
extern TransitionStep skater_base_steps[17][3];

enum { ATTRACT_SKATERS = 10 };
/* the attract run's skaters. scene_choose_attract_skater shuffles a copy
 * once every ATTRACT_SKATERS runs, then takes its skaters in turn */
extern int attract_characters[ATTRACT_SKATERS];

/* select record number index of the loaded mission, counting from 0 along
 * the records' links. stage_number becomes index. it returns 1, or 0 with
 * the selection unchanged when the mission has no such record */
int select_stage_record(int index);
/* the selected record's mission, a MissionProgress value */
int get_stage_id(void);
int get_play_state(void);
int stage_initial_cell(void);
int stage_group(void);
int stage_variant(void);
void init_stage(Task *task, void *arg);
void update_stage(Task *task);
void destroy_stage(Task *task);

/* the selected record's fields */
int stage_primary_id(void);
const char *stage_mission_name(void);
int stage_partner_id(void);
int stage_texture_group(void);
int stage_flags(void);
int *stage_rank_thresholds(void);
int **stage_required_targets(void);
int **stage_excluded_targets(void);
int **stage_alternate_targets(void);
int stage_view_mode(void);
int stage_intro_camera(void);
int stage_group_options(void);
int stage_time_limit(void);

/* the index select_stage_record last selected */
extern int stage_number;

Vec3 *stage_spawn_position(void);
Angles *stage_spawn_rotation(void);
Vec3 *stage_camera_origin(void);
Vec3 *stage_camera_target(void);

/* where the skater is put when it clears the stage: the record's point for
 * the area get_stage_area returns. under PLAY_JET_TECHNIQUE, the point comes
 * from the alternate table. each call copies it into the record while
 * TASK_STAGE exists, and returns the copy */
Vec3 *get_stage_position(void);
Angles *get_stage_rotation(void);
Vec3 *stage_position_at(int index);
Angles *stage_rotation_at(int index);
Vec3 *alternate_position_at(int index);
Angles *alternate_rotation_at(int index);

#endif
