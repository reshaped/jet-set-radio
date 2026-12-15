#ifndef JGR_LIGHT_PROP_H
#define JGR_LIGHT_PROP_H

#include "stages/motion_prop.h"

/* a Kogane prop that a hit knocks into the air. it bounces at most once
 * and vanishes a second after the hit. a placement inside an area's volume
 * is linked to the area task. the prop of a linked placement starts on the
 * area's hits, not on its own body's */
typedef struct {
    Task task;
    StageObjectPlacement *placement;
    TaskPlacement *scaled;
    int state;
    Vec3 position;
    Angles rotation;
    Vec3 scale;
    Model *model;
    int object_state;
    TextureList *textures;
    int reserved;
    CollisionBody *body;
    Sphere *sphere;
    Hit *hits, *contacts;
    BoundingSphere bounds;
    unsigned timer;
    SoundEffect *sound;
    int reserved_sound, sound_id;
    Vec3 velocity;
    Angles spin;
} LightProp;

typedef struct {
    Command command;
    Model *model;
    TextureList *textures;
} LightCommand;

void init_light_prop(LightProp *prop, StageObjectPlacement *placement);
void destroy_light_prop(LightProp *prop);
void update_light_prop(LightProp *prop);
void draw_light_prop(LightProp *prop);
void prepare_light_prop(LightProp *prop);
void init_light_command(LightProp *prop, LightCommand *cmd);
void destroy_light_command(LightCommand *cmd);
void draw_light_command(LightCommand *cmd);

static inline void place_light_prop(LightProp *prop)
{
    njPushMatrixEx();
    translate(prop->position.x, prop->position.y, prop->position.z);
    njRotateXYZ(0, prop->rotation.x, prop->rotation.y, prop->rotation.z);
    scale_matrix(prop->scale.x, prop->scale.y, prop->scale.z);
}

#endif
