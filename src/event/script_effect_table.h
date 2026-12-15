#ifndef JGR_SCRIPT_EFFECT_TABLE_H
#define JGR_SCRIPT_EFFECT_TABLE_H

#include "motion/motion.h"

enum { SCRIPT_CURVE_POINTS = 11 };
/* play_script_player_sound and play_script_partner_sound take an ID below
 * SCRIPT_SOUNDS. an ID below SCRIPT_SKATER_SOUNDS plays that sample of
 * BANK_SKATER. a later ID plays sample ID - SCRIPT_SKATER_SOUNDS of the
 * event skater's voice bank, or of the partner's */
#define SCRIPT_SOUNDS 31
#define SCRIPT_SKATER_SOUNDS 15

/* sample effect of bank. a negative bank makes effect an enemy sound code, as
 * play_script_enemy_sound takes one */
typedef struct {
    int bank;
    int effect;
} ScriptModelEffect;

/* the sounds play_script_model_effect plays, by ID */
#define SCRIPT_MODEL_EFFECTS 8
extern ScriptModelEffect script_model_effects[SCRIPT_MODEL_EFFECTS];
/* each sound ID's bank: BANK_SKATER, or BANK_SKATER_VOICE for the event
 * skater and BANK_PLAYBACK_VOICE for the partner */
extern int script_player_banks[SCRIPT_SOUNDS],
    script_partner_banks[SCRIPT_SOUNDS];
extern Vec3 script_player_ease_in[SCRIPT_CURVE_POINTS],
    script_player_ease_out[SCRIPT_CURVE_POINTS];
extern Vec3 script_partner_ease_in[SCRIPT_CURVE_POINTS],
    script_partner_ease_out[SCRIPT_CURVE_POINTS];
/* the rotation apply_script_player_pose starts from, all zero */
extern Angles script_pose_rotation;
/* where show_script_player_effect's effect draws before the clip's position
 * keys move it */
extern Vec3 script_effect_offset;
/* a stage cell for restore_script_stage_cell to set, or -1 for none.
 * nothing saves one, so it stays -1 */
extern int saved_stage_cell;

#endif
