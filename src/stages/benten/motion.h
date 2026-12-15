#ifndef JGR_STAGE3_MOTION_H
#define JGR_STAGE3_MOTION_H

#include "stages/stage_motion_start.h"
#include "stages/benten/district.h"
#include "collision/body_model.h"
#include "motion/key_draw.h"
#include "sound/playback.h"

typedef struct {
    Task task;
    int state;
    Vec3 position;
    Angles rotation;
    TextureList *textures;
    Model *model;
    KeyMotion *motion;
    int track;
    float frame;
    CollisionBody *body;
    CollisionGroup *collision;
    Hit *body_hits, *hits;
    SoundEffect *sound;
    signed char warned;
} StageMotion;

typedef struct {
    Command command;
    TextureList *textures;
    Model *model;
    KeyMotion *motion;
    float frame;
} StageMotionCommand;

/* the trains start_stage_motion can start, each as a track and the motion
 * frame to start at */
extern StageMotionStart stage_motion_starts[8];
/* 1 while the track has a train, and 0 otherwise */
extern signed char stage_motion_active[BENTEN_TRACK_COUNT];
/* each track's train, or null */
/* @bug in the original, start_stage_motion puts every train in entry 0 */
extern Task *stage_motion_tasks[BENTEN_TRACK_COUNT];

/* start the train stage_motion_starts[start_index] names, as a child of
 * parent. nothing starts while its track has a train */
void start_stage_motion(Task *parent, int start_index);
void init_stage_motion(StageMotion *prop);
void update_stage_motion(StageMotion *prop);
void draw_stage_motion(StageMotion *prop);
void destroy_stage_motion(StageMotion *prop);
void stage_motion_position(KeyMotion *motion, int frame, Vec3 *out);
void stage_motion_rotation(KeyMotion *motion, int frame, Angles *out);
/* whether the lower trains run while the camera is in cell */
int lower_trains_run(int cell);
void init_stage_motion_command(StageMotion *prop, StageMotionCommand *cmd);
void draw_stage_motion_command(StageMotionCommand *cmd);
void destroy_stage_motion_command(StageMotionCommand *cmd);

#endif
