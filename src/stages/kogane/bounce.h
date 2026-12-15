#ifndef JGR_STAGE2_BOUNCE_H
#define JGR_STAGE2_BOUNCE_H

#include "stages/motion_prop.h"

typedef struct {
    Task task;
    StageObjectPlacement *placement;
    TaskPlacement *scaled;
    int state;
    Vec3 position;
    Angles rotation;
    Vec3 scale;
    Model *model, *near_model, *far_model;
    TextureList *textures, *near_textures, *far_textures;
    int reserved;
    float lod_distance_squared;
    int object_state;
    CollisionBody *body;
    Sphere *sphere;
    Hit *hits, *contacts;
    BoundingSphere bounds;
    unsigned timer;
    SoundEffect *sound;
    int reserved_sound;
    int sound_id;
    Vec3 velocity;
    Angles spin;
} Stage2Bounce;

typedef struct {
    Command command;
    Model *model;
    TextureList *textures;
} Stage2BounceCommand;

void init_stage2_bounce(Stage2Bounce *prop, StageObjectPlacement *placement);
void destroy_stage2_bounce(Stage2Bounce *prop);
/* a hit throws the prop along the hitter's direction at the hitter's speed.
 * the prop leaves upward at half that speed, spinning at random. a prop
 * whose placement is linked to an area takes the area's hits as its own.
 * falling, the prop bounces once off what its sphere touches. it deletes
 * itself just over a second after the hit */
void update_stage2_bounce(Stage2Bounce *prop);
void draw_stage2_bounce(Stage2Bounce *prop);
void prepare_stage2_bounce(Stage2Bounce *prop);
void init_stage2_bounce_command(Stage2Bounce *prop, Stage2BounceCommand *cmd);
void destroy_stage2_bounce_command(Stage2BounceCommand *cmd);
void draw_stage2_bounce_command(Stage2BounceCommand *cmd);

static inline void place_stage2_bounce(Stage2Bounce *prop)
{
    njPushMatrixEx();
    translate(prop->position.x, prop->position.y, prop->position.z);
    njRotateXYZ(0, prop->rotation.x, prop->rotation.y, prop->rotation.z);
    scale_matrix(prop->scale.x, prop->scale.y, prop->scale.z);
}

#endif
