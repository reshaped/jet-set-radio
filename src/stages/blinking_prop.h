#ifndef JGR_BLINKING_PROP_H
#define JGR_BLINKING_PROP_H

#include "stages/motion_prop.h"

typedef struct {
    Task task;
    int state;
    unsigned flags;
    Vec3 position;
    Angles rotation;
    Vec3 scale;
    TextureList *textures;
    Model *model;
    Motion *motion;
    float frame, timer;
    CollisionBody *body;
    Hit *hits;
    Stage3Placement *placement;
    int sound_id;
} BlinkingProp;

enum { BLINK_HIDDEN = 1 };

enum BlinkState {
    BLINK_INIT = 0,
    BLINK_WAIT_FOR_HIT = 1,
    BLINK_PLAY = 2,
    BLINK_HOLD = 3,
    BLINK_FLASH = 4,
    BLINK_DELETE = 5
};

/* the callbacks of create_blinking_prop. the skater's hit plays the motion
 * once and holds its last frame. after 3 seconds the prop blinks for 2 and
 * deletes itself. destroy clears the placement's task */
void init_blinking_prop(BlinkingProp *prop, void *arg);
void update_blinking_prop(Task *task);
void draw_blinking_prop(BlinkingProp *prop);
void destroy_blinking_prop(Task *task);

#endif
