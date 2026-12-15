#ifndef JGR_FIRE_SQUAD_TRAIL_H
#define JGR_FIRE_SQUAD_TRAIL_H

#include "enemy/fire_squad/fire_squad.h"
#include "effect/trail_segments.h"

enum { FIRE_SQUAD_SAMPLES = 20 };

/* register_fire_squad_member_trail registers the segment from the source to
 * sample last every FIRE_TRAIL_SEGMENT_TICKS ticks.
 * check_fire_squad_member_trail reads its hit the tick after */
#define FIRE_TRAIL_SEGMENT_TICKS 3

/* fire_squad_states' indices. an extending trail adds a sample a tick while
 * no hit or block stops it. it retracts once the trail's ticks reach
 * source->duration, or once the member sets TRAIL_RETRACTING. first then
 * rises and last falls a tick until they meet. the trail then sets
 * TRAIL_FINISHED for its member to delete it */
enum FireTrailState {
    FIRE_TRAIL_START,
    FIRE_TRAIL_EXTEND,
    FIRE_TRAIL_RETRACT,
    FIRE_TRAIL_FINISH
};

struct FireSquadTrail {
    Task task;
    int state;
    Angles angles;
    unsigned flags;
    /* ticks is how long the trail has extended. pulse_ticks is how long
     * since it started or last made a pulse */
    unsigned short ticks, pulse_ticks;
    union {
        struct {
            FireSquadSource *source;
            unsigned timer;
            /* the samples in use run from first to last */
            signed char texture, tip_texture, first, last;
            Vec3 points[FIRE_SQUAD_SAMPLES], directions[FIRE_SQUAD_SAMPLES];
        };
        /* on SH-4 the fields before points fill one Vec3. vectors[i] is then
         * points[i - 1], and vectors[FIRE_SQUAD_SAMPLES + i] is
         * directions[i - 1] */
        Vec3 vectors[1 + 2 * FIRE_SQUAD_SAMPLES];
    };
    float scales[FIRE_SQUAD_SAMPLES];
    float alphas[FIRE_SQUAD_SAMPLES];
    float speeds[FIRE_SQUAD_SAMPLES];
    signed char models[FIRE_SQUAD_SAMPLES];
    float *rates;
    Segment *segment;
    Hit *segment_hit;
    CollisionBody *bodies[FIRE_SQUAD_SAMPLES];
    Hit *hits[FIRE_SQUAD_SAMPLES];
};

#define FIRE_SQUAD_TRAIL(task) ((FireSquadTrail *)(task))

void init_fire_squad_member_trail(FireSquadTrail *trail);
void destroy_fire_squad_member_trail(FireSquadTrail *trail);
void update_fire_squad_member_trail(FireSquadTrail *trail);
/* the tip is drawn at sample last - 1, and samples first to last - 2
 * behind it */
void draw_fire_squad_member_trail(FireSquadTrail *trail);
void advance_fire_squad_member_trail(FireSquadTrail *trail);
void register_fire_squad_member_trail(FireSquadTrail *trail);
/* the lowest sample below last whose body is hit becomes last. a segment
 * hit lowers last while sample last lies farther from the source than the
 * hit. a hit on anything but the skater makes a pulse there once
 * pulse_ticks passes a second */
void check_fire_squad_member_trail(FireSquadTrail *trail);

#endif
