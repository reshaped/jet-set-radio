#ifndef JGR_STAGE2_TRACK_PROP_H
#define JGR_STAGE2_TRACK_PROP_H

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
    KeyMotion *track;
    float frame;
    unsigned timer;
    float lod_distance_squared;
    CollisionBody *body;
    Sphere *sphere;
    Hit *hits, *contacts;
    BoundingSphere bounds;
    SoundEffect *sound;
    int reserved_sound, sound_id;
    Vec3 velocity;
    Angles spin;
} TrackProp;

typedef struct {
    Command command;
    Model *model;
    TextureList *textures;
    KeyMotion *track;
    float frame;
} TrackCommand;

/* set up the prop from placement and the stage_object_ tables at its index.
 * they must point at group 3's, as spawn_stage2_group3 sets them. the prop
 * plays placement->data.track */
void init_stage2_track_prop(TrackProp *prop, StageObjectPlacement *placement);
void destroy_stage2_track_prop(TrackProp *prop);

/* the prop plays its track in a loop. at rest, a hit from the skater throws
 * it along the skater's direction at the skater's speed. it leaves upward at
 * half that speed. falling, the prop bounces once off what its sphere
 * touches. it deletes itself just over a second after the hit */
void update_stage2_track_prop(TrackProp *prop);
void draw_stage2_track_prop(TrackProp *prop);
void prepare_stage2_track_prop(TrackProp *prop);
void init_stage2_track_command(TrackProp *prop, TrackCommand *cmd);
void destroy_stage2_track_command(TrackCommand *cmd);
void draw_stage2_track_command(TrackCommand *cmd);

/* push the matrix that places the prop. the caller pops it */
static inline void place_stage2_track_prop(TrackProp *prop)
{
    njPushMatrixEx();
    translate(prop->position.x, prop->position.y, prop->position.z);
    njRotateXYZ(0, prop->rotation.x, prop->rotation.y, prop->rotation.z);
    scale_matrix(prop->scale.x, prop->scale.y, prop->scale.z);
}

#endif
