#ifndef JGR_STAGELAST_TRAIL_STEPS_H
#define JGR_STAGELAST_TRAIL_STEPS_H

struct Trail;

typedef void (*TrailStep)(struct Trail *trail);

/* the step update_trail runs for each TrailState */
extern TrailStep stagelast_trail_steps[4];

/* extend_trail adds a point a tick, to TRAIL_COUNT, while no hit or block
 * stops the tip. trail->ticks counts the ticks it has extended. once that
 * count reaches source->duration, retract_trail raises first and lowers last
 * a tick until they meet. finish_trail then deletes the trail */
void start_trail(struct Trail *trail);
void extend_trail(struct Trail *trail);
void retract_trail(struct Trail *trail);
void finish_trail(struct Trail *trail);

#endif
