#ifndef JGR_EFFECT_MOTION_H
#define JGR_EFFECT_MOTION_H

#include "motion/mesh.h"
#include "effect/player_effect_assets.h"
#include "effect/player_effect_data.h"
#include "draw/matrix.h"
#include "draw/ninja_state.h"
#include "motion/keyframes.h"
#include "player/player.h"
#include "task/draw.h"
#include "textures/texture.h"

/* the sphere an effect tests before it draws: a radius of EFFECT_CULL_RADIUS
 * about the current matrix's origin, or in draw_ribbon about the first
 * ribbon's newest endpoint. the test fails where the center lies deeper than
 * EFFECT_DRAW_DISTANCE */
#define EFFECT_CULL_RADIUS 25.0F
#define EFFECT_DRAW_DISTANCE 500.0F

/* Ninja's NJS_POINT3COL, in the game's vertex and texture types. colors,
 * and uv when it isn't null, hold an entry for each of the count positions */
typedef struct {
    Vec3 *positions;
    unsigned *colors;
    TextureCoord *uv;
    unsigned count;
} TrackPolygon;

void njDrawPolygon3D(TrackPolygon *polygon, int count, unsigned flags);

typedef struct {
    Vec3 force, acceleration, velocity, position;
} EffectMotion;

/* motion's first track must be a ScaleTrack. set *out to the value of its
 * position key index, and return 1. index counts keys, not frames. return 0
 * and leave *out when the track has no position keys or none at index */
int effect_position_key(KeyMotion *motion, unsigned index, Vec3 *out);
/* zero every vector of motion and return 1, or return 0 for a null motion */
int clear_effect_motion(EffectMotion *motion);
void effect_spring_force(Vec3 *out, Vec3 *target, EffectMotion *motion,
                         float stiffness);
/* add_effect_force adds to the force the next advance_effect_motion applies.
 * that step adds the force over GAME_TICKS_PER_SECOND to the velocity, and
 * the velocity to the position. it then clears the force */
void add_effect_force(EffectMotion *motion, Vec3 *force);
void advance_effect_motion(EffectMotion *motion);

/* player_effect_model returns player_effect_models[index], and
 * player_effect_texture returns effect_texture(index). each result points
 * into PLAYER.AFS member 16 or 17, as loaded */
Model *player_effect_model(int index);
TextureList *player_effect_texture(unsigned index);

#endif
