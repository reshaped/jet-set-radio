#ifndef JGR_EFFECT_HIT_H
#define JGR_EFFECT_HIT_H

#include "textures/texture.h"
#include "motion/motion.h"
#include "task/task.h"

/* player_hits.c creates these under TASK_HUD_ROOT. the hit sequence's arg is
 * the skater's task ID. the attached hit, billboard hit and hit trail take arg
 * as part | player_id << HIT_PLAYER_SHIFT. player_id is that task ID.
 * part, arg & HIT_PART_MASK, is the PairHit.part of the skater's side of the
 * hit. nothing reads part */
enum { HIT_PART_MASK = 0xffff, HIT_PLAYER_SHIFT = 16 };

typedef struct {
    Task task;
    unsigned part, player_id;
    Model *model;
    Motion *motion;
    float frame;
} AttachedEffect;

/* a hit trail draws at the skater's effect_position of the tick before,
 * cycling through hit_trail_models a tick each. it lives three seconds, or
 * until the skater's state is PLAYER_STATE_GRAFFITI. its scale is 1,
 * falling to 0 over the last 0.6 seconds, plus a random 0 to 0.5 */
typedef struct {
    Task task;
    int player_id, part;
    int index, count;
    float scale, life;
    Vec3 position;
    Model *model;
    TextureList *texture;
} TrailEffect;

/* a hit sequence lives at most three seconds and creates a hit effect at each
 * age in hit_spawn_ages. each effect plays its motion once at half size, from
 * the skater's PLAYER_POINT_HIT_START toward PLAYER_POINT_HIT_END */
typedef struct {
    Task task;
    int player_id, remaining, age;
} HitSequence;

/* the attached and billboard hits play their motion once at the skater's
 * effect_position. the billboard's model faces the camera */
void init_attached_hit(Task *, void *);
void update_attached_hit(Task *);
void draw_attached_hit(Task *);
void init_billboard_hit(Task *, void *);
void update_billboard_hit(Task *);
void draw_billboard_hit(Task *);
void init_hit_trail(Task *, void *);
void update_hit_trail(Task *);
void draw_hit_trail(Task *);
void init_hit_sequence(Task *, void *);
void update_hit_sequence(Task *);

#endif
