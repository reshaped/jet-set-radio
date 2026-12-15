#ifndef JGR_SCRIPT_TRAIL_H
#define JGR_SCRIPT_TRAIL_H

#include "event/script_actor.h"

#include "effect/trail_segments.h"

enum ScriptTrailState {
    SCRIPT_TRAIL_START = 0,
    SCRIPT_TRAIL_EXTEND = 1,
    SCRIPT_TRAIL_RETRACT = 2,
    SCRIPT_TRAIL_FINISH = 3
};

typedef struct ScriptTrail {
    Task task;
    int state;
    Angles angles;
    unsigned flags;
    unsigned ticks; /* ticks spent extending */
    union {
        struct {
            TrailSource *source;
            unsigned timer;
            signed char texture, tip_texture, first, last;
            Vec3 points[TRAIL_COUNT], directions[TRAIL_COUNT];
        };
        /* on SH-4 the source pointer and counters fill vectors[0].
         * vectors[1] aliases points[0] */
        Vec3 vectors[1 + 2 * TRAIL_COUNT];
    };
    float scales[TRAIL_COUNT], alphas[TRAIL_COUNT], speeds[TRAIL_COUNT];
    signed char models[TRAIL_COUNT];
    KeyMotion *from_track, *to_track;
    float from_frame, to_frame;
    Vec3 from, to;
    int reserved[62];
    SoundEffect *sound;
} ScriptTrail;

/* the source of every script trail. each trail points it at its own from
 * and to before it steps */
extern TrailSource script_trail_path;
extern void (*script_trail_states[])(ScriptTrail *);

/* start a trail, a child of the camera parent, with an enemy sound at its
 * from end. from follows from_track's position keys, and to follows
 * to_track's. each end advances MOTION_STEP frames a tick and stops at its
 * track's last frame. the trail deletes itself when both ends stop, unless it
 * has finished retracting by then. both tracks must stay valid until the
 * trail deletes itself or finishes */
Task *create_script_trail(KeyMotion *from_track, KeyMotion *to_track);
void init_script_trail(ScriptTrail *trail);
void update_script_trail(ScriptTrail *trail);
void draw_script_trail(ScriptTrail *trail);
void destroy_script_trail(ScriptTrail *trail);
void step_script_trail(ScriptTrail *trail);

#endif
