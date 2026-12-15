#ifndef JGR_STAGE3_PROPS_H
#define JGR_STAGE3_PROPS_H

#include "stages/draw.h"
#include "collision/body_model.h"
#include "sound/playback.h"

enum Stage3KnockState {
    STAGE3_KNOCK_IDLE,
    STAGE3_KNOCK_AIRBORNE,
    STAGE3_KNOCK_REMOVE
};

/* the prop spawn_stage3_group5 makes for a group 5 placement other than a
 * breakable or a UV prop. the skater's hit knocks it flying for
 * GAME_TICKS_PER_SECOND + 1 ticks, and then it deletes itself.
 * spawn_stage3_group5 makes it again the next time change_stage3_objects
 * enters its cell */
typedef struct {
    Task task;
    Stage3Placement *placement;
    int state;
    Vec3 position;
    Angles rotation;
    Vec3 scale;
    Model *model;
    TextureList *textures;
    int reserved;
    UvAnimation *uv;
    CollisionBody *body;
    Sphere *sphere;
    Hit *hits, *contacts;
    BoundingSphere bounds;
    unsigned timer;
    SoundEffect *sound;
    int reserved_sound, sound_id;
    Vec3 velocity;
    Angles spin;
} Stage3KnockProp;

/* arg is the prop's group 5 Stage3Placement */
void init_stage3_knock_prop(Stage3KnockProp *prop, void *arg);
void destroy_stage3_knock_prop(Stage3KnockProp *prop);
void update_stage3_knock_prop(Stage3KnockProp *prop);
void draw_stage3_knock_prop(Stage3KnockProp *prop);
void prepare_stage3_knock_prop(Stage3KnockProp *prop);

#endif
