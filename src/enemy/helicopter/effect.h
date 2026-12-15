#ifndef JGR_HELICOPTER_EFFECT_H
#define JGR_HELICOPTER_EFFECT_H

#include "timing.h"
#include "enemy/helicopter/helicopter.h"

/* helicopter_effect_steps' indices, which HelicopterEffect.state holds */
enum HelicopterEffectState {
    HELICOPTER_EFFECT_START,
    HELICOPTER_EFFECT_FLIGHT,
    HELICOPTER_EFFECT_IMPACT,
    HELICOPTER_EFFECT_EXPIRE
};
/* helicopter_effect_steps' length, an entry a state */
#define HELICOPTER_EFFECT_STATE_COUNT 4

enum HelicopterEffectFlags {
    HELICOPTER_EFFECT_BODY_VISIBLE = 0x10000,
    HELICOPTER_EFFECT_FLASH = 0x20000,
    HELICOPTER_EFFECT_RING = 0x40000,
    HELICOPTER_EFFECT_TRAIL = 0x200000
};

/* trail's length. the shot writes a sample every other tick in flight, and
 * every tick from its impact on */
#define HELICOPTER_TRAIL_SAMPLES GAME_TICKS_PER_SECOND

/* the trail's texture spans this much of u a segment. in flight, scroll
 * moves back as far each tick */
#define HELICOPTER_TRAIL_U_STEP 0.125F

/* a helicopter's shot. its model homes on the skater and leaves a trail of
 * its path. its flash and ring stay at origin, the launch point. target is
 * only where the shot first aims. alpha is the ring's offset material
 * alpha, 0 until it fades. trail[index] is the newest sample, and scroll the
 * texture's u there. alternate is nonzero on every other tick */
typedef struct {
    Task task;
    unsigned short state;
    short type;
    float alpha;
    int reserved_origin[2];
    Vec3 origin, position, center, target;
    Angles rotation;
    int reserved_rotation[6];
    unsigned flags;
    int timer;
    Vec3 direction;
    float speed;
    Vec3 trail[HELICOPTER_TRAIL_SAMPLES];
    short index, alternate;
    Vec3 axis;
    int phase, phase_step;
    float radius, scroll;
    int pitch_step, yaw_step;
    Model *model;
    TextureList *textures;
    Model *flash, *ring;
    int reserved_models[2];
    TextureList *flash_textures;
    int reserved_textures[2];
    TextureList *ring_textures;
    Motion *motion, *flash_motion, *ring_motion;
    int reserved_motions[2];
    float frame, flash_frame, ring_frame;
    int reserved_frames[2];
    Segment *segment;
    Hit *hits;
    CollisionBody *body;
    Hit *body_hits;
    SoundEffect *sound;
} HelicopterEffect;

void advance_helicopter_trail(HelicopterEffect *);
/* register the shot's body for the next collision pass, until state
 * reaches HELICOPTER_EFFECT_EXPIRE. its hits land in body_hits */
void register_helicopter_effect(HelicopterEffect *);
/* advance the flash and the ring a frame each, and clear each one's flag as
 * its clip ends */
void animate_helicopter_effect(HelicopterEffect *);
/* draw trail as two crossed ribbons, from the newest sample to the oldest.
 * they widen toward the oldest, and their oldest 15 segments fade out. the
 * caller must have pushed a matrix, and index must lie in 0 to
 * HELICOPTER_TRAIL_SAMPLES - 1. the samples are world positions, so this
 * replaces the top matrix with a copy of the one below. that copy stays on
 * top on return */
void draw_helicopter_trail(HelicopterEffect *);

/* delete a shot whose target is its position, and otherwise aim it at
 * target */
void start_helicopter_effect(Task *);
/* the shot reaches HELICOPTER_EFFECT_IMPACT once its segment or its body
 * hits. a shot that flies more than 10 seconds is deleted */
void helicopter_effect_flight(Task *);
void helicopter_effect_impact(Task *);
/* delete the shot a second after its impact */
void helicopter_effect_expire(Task *);

extern TaskCallback helicopter_effect_steps[HELICOPTER_EFFECT_STATE_COUNT];

/* the trail's width at its ends, which draw_helicopter_trail turns to the
 * camera's yaw. corners 0 and 1 span one ribbon at the newest sample, and 2
 * and 3 the other. corners 4 to 7 span the same at the oldest */
extern Vec3 helicopter_effect_corners[8];
extern CollisionModel helicopter_detail_collision;
/* where the trail samples the shot, in the shot's frame */
extern Vec3 helicopter_trail_offset;
/* draw_helicopter_effect fades a copy of this by the ring's alpha */
extern NinjaMaterial helicopter_effect_material;
/* home the shot on the skater. speed rises to 60 km/h over half a second.
 * pitch_step and yaw_step are each axis's turn a tick. each grows by 16 angle
 * units a tick, to at most 15 degrees. neither step exceeds the angle left on
 * its axis. center moves along the heading. position swings about it along axis
 * by radius * njSin(phase). radius shrinks 1% a tick. each swing picks a new
 * axis and phase_step at random. delete the shot where there is no skater
 * task, and enter HELICOPTER_EFFECT_IMPACT where it lies at the skater's
 * position */
void steer_helicopter_effect(HelicopterEffect *);
extern Vec3 helicopter_x_axis;

#endif
