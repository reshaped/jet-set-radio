#ifndef JGR_STAGELAST_TRAIL_H
#define JGR_STAGELAST_TRAIL_H

#include "sound/playback.h"
#include "textures/texture.h"
#include "motion/motion.h"
#include "collision/body_model.h"
#include "enemy/final/stagelast_trail_steps.h"

#include "effect/trail_segments.h"

/* point i's billboard and body are sized scales[i] * (TRAIL_SCALE + i *
 * TRAIL_GROWTH). it steps at speeds[i] times the same factor */
#define TRAIL_SCALE 2.5F
#define TRAIL_GROWTH 0.6F

/* register_trail_bodies registers the segment from the source to the tip
 * every TRAIL_SEGMENT_TICKS ticks. check_trail_hits reads its hit the tick
 * after */
#define TRAIL_SEGMENT_TICKS 3

typedef struct {
    Task task;
    Vec3 *position;
    int yaw;
    /* request is an index into stagelast_set21_lower, or 4 for none.
     * lower and upper index the lower and upper positions in use */
    unsigned char state, request, lower, upper;
    TrailSource source;
    Task *trail;
    Model *model;
    TextureList *texture;
    Motion *motion;
    int frame;
    Model *shadow;
    TextureList *shadow_texture;
    int reserved[3];
    SoundEffect *sound;
} TrailEmitter;

typedef struct Trail {
    Task task;
    int state;
    Angles angles;
    unsigned flags;
    unsigned ticks;
    union {
        struct {
            TrailSource *source;
            unsigned timer;
            /* the trail uses points first through last */
            signed char texture, tip_texture, first, last;
            Vec3 points[TRAIL_COUNT], directions[TRAIL_COUNT];
        };
        /* on SH-4 the fields before points fill one Vec3. vectors[i] is then
         * points[i - 1], and vectors[TRAIL_COUNT + i] is directions[i - 1] */
        Vec3 vectors[1 + 2 * TRAIL_COUNT];
    };
    float scales[TRAIL_COUNT], alphas[TRAIL_COUNT], speeds[TRAIL_COUNT];
    signed char models[TRAIL_COUNT];
    Segment *segment;
    Hit *segment_hit;
    CollisionBody *bodies[TRAIL_COUNT];
    Hit *hits[TRAIL_COUNT];
    SoundEffect *sound;
} Trail;

/* source and the points it names must outlive the trail, which reads them
 * every tick */
Task *create_trail(Task *parent, TrailSource *source);
void update_trail_segments(Trail *trail);
void register_trail_bodies(Trail *trail);
void check_trail_hits(Trail *trail);

/* the tip is drawn at last - 1, and points first to last - 2 behind it */
void draw_trail(Trail *trail);

enum TrailState { TRAIL_BEGIN, TRAIL_EXTEND, TRAIL_RETRACT, TRAIL_FINISH };

/* init_trail makes every point's body from this one model */
extern CollisionModel stagelast_trail_model;

#endif
