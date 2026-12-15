#ifndef JGR_GRAFFITI_PROMPT_H
#define JGR_GRAFFITI_PROMPT_H

#include "graffiti/graffiti_score.h"

enum { PROMPT_SHOW, PROMPT_DROP };
/* PROMPT_BOB_STEP is the angle the bob's sine advances each tick, 72 ticks
 * to a cycle */
enum { PROMPT_CAPACITY = 3, PROMPT_BOB_STEP = 5 * ANGLE_FULL_TURN / 360 };
#define PROMPT_DROP_TICKS 6

typedef struct {
    int gesture, fading, hidden, reserved;
    int points;
    Vec3 position;
    float bob, drop, scale;
    int reserved_delay, delay;
    float progress;
    int popup_id;
    Model *model;
    Motion *motion;
    float frame;
} GesturePrompt;

typedef struct {
    Task task;
    int state, draw_points;
    GesturePrompt items[PROMPT_CAPACITY];
    int count, current, reserved, timer;
} GraffitiPrompt;

/* row n - 1 holds the screen positions for a sequence of n gestures */
extern Vec3 graffiti_prompt_positions[3][3];
/* indexed by gesture. drop_graffiti_prompt swaps a prompt over to the
 * dropped_ tables */
extern Model **gesture_models, **dropped_gesture_models;
extern Motion **gesture_motions, **dropped_gesture_motions;

/* the skater's task supplies the sequence, one to three gestures long. the
 * original's init never returns without that task. a prompt deletes itself
 * once every gesture has shrunk away and its popup is gone */
void init_graffiti_prompt(GraffitiPrompt *);
void update_graffiti_prompt(GraffitiPrompt *);
void draw_graffiti_prompt(GraffitiPrompt *);

#endif
