#include "motion/motion.h"
#include "effect/effect_code.h"
#include "event/script_effect_table.h"
#include "sound/playback.h"

ScriptModelEffect script_model_effects[SCRIPT_MODEL_EFFECTS] = {
    {BANK_STAGE_SHOT, 36},    {-1, PACK_EFFECT(-1, 16)},
    {BANK_STAGE_VOICE, 4},    {BANK_STAGE_MIDI, 15},
    {BANK_STAGE_MIDI, 16},    {-1, PACK_EFFECT(24, 0)},
    {-1, PACK_EFFECT(24, 1)}, {-1, PACK_EFFECT(24, 2)},
};

#define SOUND_BANKS(voice)                                                     \
    {BANK_SKATER, BANK_SKATER, BANK_SKATER, BANK_SKATER, BANK_SKATER,          \
     BANK_SKATER, BANK_SKATER, BANK_SKATER, BANK_SKATER, BANK_SKATER,          \
     BANK_SKATER, BANK_SKATER, BANK_SKATER, BANK_SKATER, BANK_SKATER,          \
     voice,       voice,       voice,       voice,       voice,                \
     voice,       voice,       voice,       voice,       voice,                \
     voice,       voice,       voice,       voice,       voice,                \
     voice}

#define EASE_POINT(value) {value, 0.0F, 0.0F}
#define EASE_OUT                                                               \
    {EASE_POINT(0.0F),   EASE_POINT(0.184F), EASE_POINT(0.350F),               \
     EASE_POINT(0.500F), EASE_POINT(0.629F), EASE_POINT(0.741F),               \
     EASE_POINT(0.833F), EASE_POINT(0.905F), EASE_POINT(0.958F),               \
     EASE_POINT(0.990F), EASE_POINT(1.0F)}

#define EASE_IN                                                                \
    {EASE_POINT(0.0F),   EASE_POINT(0.010F), EASE_POINT(0.027F),               \
     EASE_POINT(0.064F), EASE_POINT(0.121F), EASE_POINT(0.199F),               \
     EASE_POINT(0.301F), EASE_POINT(0.430F), EASE_POINT(0.588F),               \
     EASE_POINT(0.777F), EASE_POINT(1.0F)}

int script_player_banks[SCRIPT_SOUNDS] = SOUND_BANKS(BANK_SKATER_VOICE);
Vec3 script_player_ease_out[SCRIPT_CURVE_POINTS] = EASE_OUT;
Vec3 script_player_ease_in[SCRIPT_CURVE_POINTS] = EASE_IN;
Angles script_pose_rotation = {0, 0, 0};
Vec3 script_effect_offset = {-5, 0, 0};

/* the original leaves 4 bytes before script_distance_curve and before
 * saved_stage_cell, so each starts on an 8-byte boundary. the CURVE and
 * FRAME sections keep those gaps */
#pragma section CURVE

/* nothing reads this */
Vec3 script_distance_curve[10] = {
    {0, 1.0F, 0},   {100, 1.0F, 0}, {200, 0.9F, 0}, {300, 0.8F, 0},
    {400, 0.6F, 0}, {500, 0.5F, 0}, {600, 0.3F, 0}, {700, 0.2F, 0},
    {800, 0.1F, 0}, {900, 0.0F, 0},
};

int script_partner_banks[SCRIPT_SOUNDS] = SOUND_BANKS(BANK_PLAYBACK_VOICE);
Vec3 script_partner_ease_out[SCRIPT_CURVE_POINTS] = EASE_OUT;
Vec3 script_partner_ease_in[SCRIPT_CURVE_POINTS] = EASE_IN;

#pragma section FRAME

int saved_stage_cell = -1;
