#ifndef JGR_DIRECTIONAL_PROP_H
#define JGR_DIRECTIONAL_PROP_H

/* the includer defines PROP(name) to name its functions, and TWO_WAY and
 * GROUP_COLLISION as 0 or 1. TWO_WAY takes hits from either side.
 * GROUP_COLLISION registers a collision group in place of a body. defining
 * KEY_MOTION, as anything, plays a key track in place of a motion */
#include "stages/motion_prop.h"
#ifdef KEY_MOTION
#include "stages/shibuya/hit_prop.h"
typedef Stage1SwingCommand DirectionalCommand;
#else
typedef PropCommand DirectionalCommand;
#endif

typedef struct {
    Task task;
    StageObjectPlacement *placement;
    int reserved, state;
    Vec3 position;
    Angles rotation;
    Vec3 scale;
    Model *model, *near_model, *far_model;
    TextureList *textures, *near_textures, *far_textures;
    float lod_distance_squared;
#ifdef KEY_MOTION
    KeyMotion *track;
#else
    Motion *motion;
#endif
    float frame;
#if GROUP_COLLISION
    CollisionGroup *collision;
#else
    CollisionBody *collision;
#endif
    Hit *hits;
    SoundEffect *sound;
    int reserved_sound, sound_id;
#if TWO_WAY
    int sound_bank;
#endif
} DirectionalProp;

void PROP(init)(DirectionalProp *, StageObjectPlacement *);
void PROP(destroy)(DirectionalProp *);
void PROP(update)(DirectionalProp *);
void PROP(draw)(DirectionalProp *);
void PROP(prepare)(DirectionalProp *);
void PROP(init_command)(DirectionalProp *, DirectionalCommand *);
void PROP(destroy_command)(DirectionalCommand *);
void PROP(draw_command)(DirectionalCommand *);

/* the axis each variant passes to accept_direction. all three hold -X */
extern Vec3 one_way_prop_axis, two_way_prop_axis, one_way_group_prop_axis;

#endif
