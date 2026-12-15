#ifndef JGR_KNOCK_PROP_H
#define JGR_KNOCK_PROP_H

#include "stages/motion_prop.h"

typedef struct {
    Task task;
    StageObjectPlacement *placement;
    int state;
    Vec3 position;
    Angles rotation;
    Model *model, *near_model, *far_model;
    TextureList *textures, *near_textures, *far_textures;
    float lod_distance_squared;
    int reserved;
    CollisionBody *body;
    Hit *hits;
    unsigned timer;
    SoundEffect *sound;
    int reserved_sound, sound_id;
    Vec3 velocity;
    Angles spin;
} KnockProp;

typedef struct {
    Command command;
    Model *model;
    TextureList *textures;
} KnockCommand;

/* the placement's index selects the models, textures and collision. the
 * placement is kept until destroy_knock_prop clears its task */
void init_knock_prop(KnockProp *prop, StageObjectPlacement *placement);
void destroy_knock_prop(KnockProp *prop);
/* the skater's hit throws the prop along the skater's direction at 1.2
 * times the skater's speed. it plays sound_id unless sound_id is negative. a
 * second after the hit, the prop is removed */
void update_knock_prop(KnockProp *prop);
void draw_knock_prop(KnockProp *prop);
void prepare_knock_prop(KnockProp *prop);
void init_knock_command(KnockProp *prop, KnockCommand *cmd);
void destroy_knock_command(KnockCommand *cmd);
void draw_knock_command(KnockCommand *cmd);

static inline void place_knock_prop(KnockProp *prop)
{
    njPushMatrixEx();
    translate(prop->position.x, prop->position.y, prop->position.z);
    njRotateXYZ(0, prop->rotation.x, prop->rotation.y, prop->rotation.z);
}

#endif
