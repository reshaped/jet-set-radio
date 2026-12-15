#ifndef JGR_KEY_DRAW_H
#define JGR_KEY_DRAW_H

#include "motion/keyframes.h"
#include "motion/shadow.h"

typedef void (*KeyRenderer)(Model *, KeyState *);
typedef void (*VectorSampler)(Model *, VectorKey *, KeyState *, unsigned);
typedef void (*RotationSampler)(Model *, RotationKey *, KeyState *, unsigned);

/* the samplers of each channel, by KeyState.mode */
extern VectorSampler position_samplers[KEY_SAMPLER_COUNT],
    scale_samplers[KEY_SAMPLER_COUNT];
extern RotationSampler rotation_samplers[KEY_SAMPLER_COUNT];
/* draw model posed by motion at frame, as toon meshes. frame must be at least 0
 * and under motion->frames. a motion->channels of KEY_CHANNEL_COUNT or more
 * draws nothing */
void draw_key_motion(Model *model, KeyMotion *motion, float frame);
/* draw the same pose as extruded shadow volumes */
void jtCnkShadowDrawMotion(Model *model, KeyMotion *motion, float frame);
/* draw model's shadow volumes in its bind pose */
void draw_shadow_object(Model *model);

/* the track layout of each channel mask, and the toon walker of each layout */
extern const int key_formats[KEY_CHANNEL_COUNT];
extern KeyRenderer key_renderers[KEY_TRACK_COUNT];
/* each draws model's joints in preorder from tracks of one layout. a channel
 * that the layout lacks takes the joint's bind transform. state->track steps
 * past one track at every joint */
void draw_key_positions(Model *model, KeyState *state);
void draw_key_rotations(Model *model, KeyState *state);
void draw_key_scales(Model *model, KeyState *state);

/* the same table and walkers for the shadow volumes */
extern const int shadow_formats[KEY_CHANNEL_COUNT];
extern KeyRenderer shadow_renderers[KEY_TRACK_COUNT];
void draw_shadow_positions(Model *model, KeyState *state);
void draw_shadow_rotations(Model *model, KeyState *state);
void draw_shadow_scales(Model *model, KeyState *state);

/* each applies one channel of a joint at state's sample. key is the first of
 * the channel's count keys. a channel without keys takes the joint's bind
 * transform. the linear samplers blend the two keys around the sample. the
 * spline samplers also weigh the key on either side of those two */
void linear_position(Model *model, VectorKey *key, KeyState *state,
                     unsigned count);
void linear_rotation(Model *model, RotationKey *key, KeyState *state,
                     unsigned count);
void linear_scale(Model *model, VectorKey *key, KeyState *state,
                  unsigned count);
void spline_position(Model *model, VectorKey *key, KeyState *state,
                     unsigned count);
void spline_rotation(Model *model, RotationKey *key, KeyState *state,
                     unsigned count);
void spline_scale(Model *model, VectorKey *key, KeyState *state,
                  unsigned count);

#endif
