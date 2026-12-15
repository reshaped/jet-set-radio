#ifndef JGR_CHARACTER_SELECT_H
#define JGR_CHARACTER_SELECT_H

#include "menu/garage_menu.h"
#include "menu/garage_assets.h"
#include "task/task.h"
#include "motion/motion.h"

/* selected_slot once B leaves the menu, past every display slot */
enum { SKATER_SLOT_CANCELLED = 16 };

/* how long a pan's eye and target take, in 30 Hz frames. the menu shows the
 * new skater once the eye reaches frame PAN_HALFWAY, half its pan */
#define PAN_EYE_FRAMES 60.0F
#define PAN_TARGET_FRAMES 15.0F
#define PAN_HALFWAY 30.0F

enum {
    SKATER_SELECT_START,
    SKATER_SELECT_FADE_IN,
    SKATER_SELECT_BROWSE,
    SKATER_SELECT_PAN,
    SKATER_SELECT_POSE,
    SKATER_SELECT_FADE_OUT,
    SKATER_SELECT_FINISH
};

enum {
    SKATER_POSE_IDLE,
    SKATER_POSE_START,
    SKATER_POSE_BLEND,
    SKATER_POSE_PLAY,
    SKATER_POSE_DONE
};

/* display slots number the skaters in the order left and right step through
 * them. player_slot is 0 for the player's pick and 1 for the rival's.
 * select_motion_state is a SKATER_POSE_*, and pose_ticks counts the ticks
 * since the pose began */
typedef struct {
    Task task;
    unsigned state;
    int selected_slot, previous_slot;
    float camera_eye_frame, camera_target_frame;
    int select_motion_state;
    unsigned mode, player_slot;
    int reserved, pose_ticks, confirmed;
} CharacterSelect;

typedef struct {
    int id[GARAGE_SKATERS];
} CharacterVoiceIds;

/* skater_by_slot maps a display slot to a skater ID, and slot_by_skater maps
 * back. skater_available is 1 for a skater the pick can take and -1 for one
 * it can't. the voice tables and garage_camera_tracks are by skater ID */
extern int skater_by_slot[GARAGE_SKATERS];
extern signed char skater_available[GARAGE_SKATERS];
extern int slot_by_skater[GARAGE_SKATERS];
extern CharacterVoiceIds character_voice_ids;
/* the pose tick each skater's voice plays at */
extern int character_voice_ticks[GARAGE_SKATERS];
/* each skater's pose camera. a skater with no pose has an entry pointing at a
 * null track. picking that skater fades out at once */
extern KeyMotion **garage_camera_tracks[GARAGE_SKATERS];

/* fill skater_available and skater_by_slot, and restart each skater's idle
 * motion. selected_slot starts at Beat's display slot, or past the previous
 * pick's, and moves on to an available skater. in SELECT_WITH_RIVAL the
 * player can't pick the rival scene->selected_skater names. the rival's pick
 * can't repeat the player's unless no other skater is available */
/* @bug in SELECT_WITH_RIVAL with the rival the only skater available, the
 * original's prepare_skater_list never returns */
void prepare_skater_list(CharacterSelect *menu);

/* the task's argument is its mode, a SELECT_*. the player's pick goes to
 * scene->selection.character. in SELECT_WITH_RIVAL a second pick follows,
 * which pans to scene->selected_skater by itself and takes it */
void update_character_select(Task *task);
void draw_character_select(Task *task);
void init_character_select(Task *task, void *arg);
void destroy_character_select(Task *task);

#endif
