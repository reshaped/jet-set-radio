#ifndef JGR_STAGE5_MOTION_H
#define JGR_STAGE5_MOTION_H

#include "stages/stage_motion_start.h"
#include "stages/models.h"
#include "event/attract.h"
#include "stages/motion_prop.h"
#include "motion/key_draw.h"

typedef struct {
    Task task;
    int state;
    Vec3 position;
    Angles rotation;
    TextureList *textures;
    Model *model;
    KeyMotion *motion;
    int track;
    float frame, speed;
    CollisionBody *body;
    CollisionGroup *collision;
    Hit *body_hits, *hits;
    SoundEffect *sound;
    signed char warned;
} Stage5Motion;

enum { STAGE5_TRACK_COUNT = 2 };

/* the train on each track, or null. a track holds one train at a time */
extern Task *stage5_motion_tasks[STAGE5_TRACK_COUNT];

/* start and stop the task that sends trains on random tracks.
 * start_stage5_random_motion does nothing while that task runs or without a
 * TASK_HUD_ROOT task */
void start_stage5_random_motion(void);
void stop_stage5_random_motion(void);
/* start a train on track, a BantamTrainTrack, with its motion at frame.
 * speed 1 plays the motion at its own pace. nothing starts while the track
 * holds a train or no TASK_STAGE_EFFECTS task exists */
void play_stage5_motion(int track, float frame, float speed);
void start_stage5_motion(int track, float frame, float speed);
void init_stage5_motion(Stage5Motion *prop);
void update_stage5_motion(Stage5Motion *prop);
void draw_stage5_motion(Stage5Motion *prop);
void destroy_stage5_motion(Stage5Motion *prop);
void stage5_motion_position(KeyMotion *motion, int frame, Vec3 *out);
void stage5_motion_rotation(KeyMotion *motion, int frame, Angles *out);

#endif
