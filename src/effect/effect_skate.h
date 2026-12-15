#ifndef JGR_EFFECT_SKATE_H
#define JGR_EFFECT_SKATE_H

#include "draw/matrix.h"
#include "motion/math.h"
#include "motion/vector.h"
#include "effect/effect_motion.h"

typedef struct {
    Command command;
    Model *model;
    Motion *motion;
    float frame;
} SkateCommand;

#define DRAW_SKATE(effect, mode)                                               \
    draw_motion((effect)->model, (effect)->motion, (effect)->frame, mode)

/* define draw, capture and render for a Type that draws one motion in mode.
 * draw tests Type's visible flag, and render doesn't. an update creates a
 * command only on a tick its effect is visible */
#define SKATE_CALLBACKS(Type, mode, draw, capture, render)                     \
    void draw(Task *task)                                                      \
    {                                                                          \
        if (origin_visible(EFFECT_CULL_RADIUS, EFFECT_DRAW_DISTANCE) &&        \
            ((Type *)task)->visible) {                                         \
            njControl3D(0);                                                    \
            DRAW_SKATE((Type *)task, mode);                                    \
        }                                                                      \
    }                                                                          \
                                                                               \
    void capture(Task *task, Command *command)                                 \
    {                                                                          \
        Type *effect = (Type *)task;                                           \
        SkateCommand *cmd = (SkateCommand *)command;                           \
        cmd->model = effect->model;                                            \
        cmd->motion = effect->motion;                                          \
        cmd->frame = effect->frame;                                            \
    }                                                                          \
                                                                               \
    void render(Command *command)                                              \
    {                                                                          \
        if (origin_visible(EFFECT_CULL_RADIUS, EFFECT_DRAW_DISTANCE)) {        \
            njControl3D(0);                                                    \
            DRAW_SKATE((SkateCommand *)command, mode);                         \
        }                                                                      \
    }

#endif
