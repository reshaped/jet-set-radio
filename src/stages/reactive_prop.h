#ifndef JGR_REACTIVE_PROP_H
#define JGR_REACTIVE_PROP_H

#include "draw/material.h"
#include "stages/view.h"
#include "stages/group.h"
#include "draw/matrix.h"
#include "stages/draw.h"
#include "sound/playback.h"

typedef struct ReactiveProp ReactiveProp;

/* a hit with one of these tags starts an idle prop's reaction, if the tag's
 * flag is set. the flags are reacts_to_motion_tag,
 * reacts_to_delayed_release_tag and priority, in the tags' order */
enum ReactiveTag {
    TAG_PROP_MOTION = 63,
    TAG_PROP_DELAYED_RELEASE = 64,
    TAG_PROP_RELEASE = 65
};

enum ReactiveState {
    REACTIVE_IDLE,
    REACTIVE_START_MOTION,
    REACTIVE_PLAY_MOTION,
    REACTIVE_FINISH_MOTION,
    REACTIVE_RELEASE,
    REACTIVE_RESET,
    REACTIVE_START_DELAY,
    REACTIVE_WAIT
};

typedef struct {
    Task task;
    int state;
    ReactiveProp *prop;
    Vec3 position;
    Angles rotation;
    Model *model;
    TextureList *textures;
    CollisionGroup *collision;
    Hit *hits;
} PropAnchor;

struct ReactiveProp {
    Task task;
    StageObjectPlacement *placement;
    int state;
    Vec3 position;
    Angles rotation;
    Vec3 sway;
    Vec3 velocity;
    int settled;
    Model *model, *near_model, *far_model;
    TextureList *textures;
    Motion *track;
    CollisionGroup *collision, *main_collision, *alt_collision;
    Hit *hits;
    Model *model_a, *alt_a;
    TextureList *textures_a;
    Model *model_b, *alt_b;
    TextureList *textures_b;
    Motion *track_b;
    Model *model_c, *alt_c;
    TextureList *textures_c;
    Motion *track_c;
    int reacts_to_motion_tag, reacts_to_delayed_release_tag, priority,
        sway_enabled;
    float spring, frame, speed;
    SoundEffect *sound;
    int reserved[2];
};

typedef struct {
    Command command;
    PropAnchor *anchor;
} AnchorCommand;

/* return the anchor, which the caller keeps in p->task, or null if none
 * was made. a model must have a child node. with one, the anchor gets a
 * child ReactiveProp with a second task ID. the child draws the mesh of the
 * model's first child, or the whole model while its motion plays. the anchor
 * draws nothing while the child starts or plays its motion. otherwise it
 * draws the model's root mesh and the siblings of its first child. without a
 * model, the anchor only registers collision's group */
/* @bug if the child can't be made, anchor->prop stays null, and
 * update_prop_anchor reads through it */
Task *create_reactive_prop(
    Task *parent, Model *model, Model *alt_model, TextureList *textures,
    Model *model_b, Model *alt_b, TextureList *textures_b, Motion *track_b,
    Model *model_c, Model *alt_c, TextureList *textures_c, Motion *track_c,
    CollisionModel *collision, CollisionModel *alt_collision,
    int reacts_to_motion_tag, int priority, int reacts_to_delayed_release_tag,
    int sway_enabled, StageObjectPlacement *p);

void njCnkEasyDrawModel(Mesh *mesh);
void init_prop_anchor(PropAnchor *anchor, void *arg);
void destroy_prop_anchor(PropAnchor *anchor);
void update_prop_anchor(PropAnchor *anchor);
void update_collision_anchor(PropAnchor *anchor);
void draw_prop_anchor(PropAnchor *anchor);
void prepare_prop_anchor(PropAnchor *anchor);
void init_anchor_command(PropAnchor *anchor, AnchorCommand *cmd);
void destroy_anchor_command(AnchorCommand *cmd);
void draw_anchor_command(AnchorCommand *cmd);
void init_reactive_prop(ReactiveProp *prop, void *arg);
void destroy_reactive_prop(ReactiveProp *prop);
void update_reactive_prop(ReactiveProp *prop);
void draw_reactive_prop(ReactiveProp *prop);

typedef struct {
    Command command;
    Model *model;
    TextureList *textures;
    Motion *motion;
    float frame;
} ReactiveCommand;

/* set the prop's matrix to its pose. register its collision group there
 * if it has one and queue_busy is clear, and otherwise clear its hits.
 * within 50 units of the stage reference, queue its model and pose for
 * replay */
void prepare_reactive_prop(ReactiveProp *prop);
void init_reactive_command(ReactiveProp *prop, ReactiveCommand *cmd);
void destroy_reactive_command(ReactiveCommand *cmd);
void draw_reactive_command(ReactiveCommand *cmd);

/* play stage_object_motion_a once on stage_object_model_a at the given
 * point, then delete the prop. from frame 16, each frame takes a twelfth off
 * its alpha */
Task *create_fading_prop(Task *parent, float x, float y, float z);

/* all zero. draw_fading_prop fades a copy of the first, and its replay
 * command a copy of the second */
extern NinjaMaterial fading_prop_material, fading_prop_command_material;

#endif
