#ifndef JGR_SCRIPT_EFFECTS_H
#define JGR_SCRIPT_EFFECTS_H

#include "draw/ninja_state.h"
#include "motion/math.h"
#include "camera/camera.h"
#include "draw/material.h"
#include "event/script_actor.h"
#include "draw/matrix.h"

enum ScriptEffectState {
    SCRIPT_FX_INIT = 0,
    SCRIPT_FX_START = 1,
    SCRIPT_FX_ANIMATE = 2,
    SCRIPT_FX_DELETE = 3
};

/* play the enemy sound that code packs with PACK_EFFECT(group, sample), as a
 * child of parent. a negative group plays the sample from BANK_ENEMY_MIDI.
 * it returns the sound, or null. position goes unread */
SoundEffect *play_script_enemy_sound(Task *parent, Vec3 *position, int code);
void script_vibration(int pattern);
/* the vibration pattern the overlay and impact effects start: strong, for 30
 * ticks */
#define SCRIPT_EFFECT_VIBRATION 17

/* the materials of the overlay and impact effects. each draw copies one and
 * sets the copy's alpha */
extern NinjaMaterial script_overlay_fade_material, script_impact_fade_material;

/* play SCRIPT_OVERLAY_EFFECT's effect at (x, y, z). the effect is a child of
 * the camera parent, and deletes itself once it has played. without a stage
 * task, this never returns where ENEMY_RIOT_WIDE's bank is resident */
void create_script_overlay_effect(float x, float y, float z);
/* play SCRIPT_IMPACT_EFFECT's effect at (x, y, z). it too is a child of the
 * camera parent, and deletes itself once it has played. variant 0 lasts 28
 * frames, at 30 a second, and variant 1 lasts 77. variant 2 is variant 1 at
 * one and a half times the size */
void create_script_impact_effect(int variant, float x, float y, float z);
/* put a joint effect at (x, y, z), or on joints 9 and 11 of the actor in slot
 * actor. a joint effect draws part 4 or part 5 of ENEMY_CHAIN's bank,
 * switching between them. a negative lifetime keeps it until the camera parent
 * goes. the port ends one with any other lifetime after that many frames, at
 * 30 a second */
/* @bug the original never ends a joint effect by its lifetime, so each one
 * lasts until the camera parent goes */
void create_joint_effect_at(float x, float y, float z, int lifetime);
void create_actor_joint_effect(int actor, int lifetime);

#endif
