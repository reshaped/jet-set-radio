#ifndef JGR_SPAWN_TASK_H
#define JGR_SPAWN_TASK_H

#include "draw/material.h"
#include "stages/spawn.h"
#include "stages/motion_prop.h"
#include "motion/key_draw.h"
#include "collision/follow.h"

/* the TRIGGER modes wait for activate_stage_spawn. at the motion's end, LOOP
 * restarts it, HOLD keeps its last frame and ONCE deletes the task */
enum SpawnPlayback {
    SPAWN_LOOP,
    SPAWN_HOLD,
    SPAWN_ONCE,
    SPAWN_TRIGGER_LOOP,
    SPAWN_TRIGGER_HOLD,
    SPAWN_TRIGGER_ONCE
};
enum SpawnState { SPAWN_WAIT, SPAWN_PLAY, SPAWN_STOP, SPAWN_REMOVE };
enum SpawnPulse { PULSE_IDLE, PULSE_EXPAND, PULSE_CONTRACT };

typedef struct SpawnTask {
    Task task;
    int state;
    StageSpawn *spawn;
    unsigned mode;
    int index;
    Model *model, *near_model, *far_model;
    TextureList *textures;
    KeyMotion *motion;
    CollisionModel *group_model, *body_model;
    CollisionGroup *group;
    CollisionBody *body;
    Hit *hits;
    const FollowShape *volume_data;
    FollowVolume *volume;
    float frame, speed, sound_range_squared;
    int sound_angle;
    Vec3 position;
    int reserved_position[3];
    Angles rotation;
    int reserved_rotation[3];
    int has_pair, pulse;
    float scale;
    Model *left, *right;
#if defined(NONMATCHING) && SHINE_SCENERY
    /* The root travels on the animation, independently of task.matrix. */
    struct {
        Model *model;
        KeyMotion *motion;
        const void *tracks;
        unsigned frames;
        float frame;
        int half;
    } sample;
#else
    int reserved_models[6];
#endif
    SoundEffect *sound;
    int sound_id, armed;
} SpawnTask;

typedef struct {
    Command command;
    Model *model;
    TextureList *textures;
    KeyMotion *motion;
    float frame;
} SpawnCommand;

/* the sound cone's axis at zero yaw. update_stage_spawn turns it by the
 * task's yaw, plus and minus half sound_angle, for the cone's two edges */
extern Vec3 stage_spawn_probe;
extern NinjaMaterial stage_spawn_material;

/* whether model's root has more than five children. a pulse scales the
 * fifth and sixth in the shared model */
int has_spawn_pair(Model *model);
void init_stage_spawn(SpawnTask *child, void *arg);
void destroy_stage_spawn(SpawnTask *child);
void update_stage_spawn(SpawnTask *child);
void draw_stage_spawn(SpawnTask *child);
void prepare_stage_spawn(SpawnTask *child);
void init_spawn_command(SpawnTask *child, SpawnCommand *command);
void destroy_spawn_command(SpawnCommand *command);
void draw_spawn_command(SpawnCommand *command);

#endif
