/* the wave Denki releases. a wave moves only by its ground probe. while it
 * follows the ground, each tick moves it onto the hit of the last tick's
 * probe */
#ifndef JGR_DENKI_CHILD_H
#define JGR_DENKI_CHILD_H

#include "enemy/denki/denki.h"

/* DenkiWave.flags. read_denki_wave_contacts sets them, and only
 * init_denki_wave clears them */
enum { WAVE_HIT_PLAYER = 1, WAVE_LOST_GROUND = 2 };

typedef struct {
    Task task;
    unsigned state;
    Vec3 position;
    Angles rotation;
    unsigned flags;
    Vec3 player_position_at_hit;
    /* a copy of denki_part_texture's names, which the wave draws with.
     * update_denki_wave rotates the first nine one place each tick */
    TextureList parts;
    TextureName names[DENKI_PART_TEXTURES];
    Motion *motion;
    float frame;
    Segment *segment;
    Hit *ground; /* the ground probe's hits */
    CollisionBody *body;
    Hit *hits; /* the body's hits */
    SoundEffect *sound;
} DenkiWave;

/* a wave's callbacks. update_denki_wave registers the probe and the body
 * after the state's callback, while the wave still follows the ground */
void init_denki_wave(Task *task);
void destroy_denki_wave(Task *task);
void update_denki_wave(Task *task);
/* draw the wave's clip, and with WAVE_HIT_PLAYER the part models at
 * player_position_at_hit, a world position. for them draw_denki_wave pops the
 * matrix stack's top, which draw_tasks pushed, and draws under the matrix
 * below. it returns with a copy of that matrix pushed in the top's place */
void draw_denki_wave(Task *task);

/* read the hits that the last tick registered. a probe without hits sets
 * WAVE_LOST_GROUND, and a body with hits sets WAVE_HIT_PLAYER. the probe's
 * first hit places the wave on the line align_to_hit_edge finds through it. the
 * wave turns along that line the way nearer its yaw, and pitches to the hit's
 * plane */
void read_denki_wave_contacts(DenkiWave *wave);
/* register the ground probe, from above the wave to below a point ahead of it.
 * then register the body, or only refresh its position, by the skater's
 * distance as DENKI_CONTACT_DISTANCE says. the TASK_PLAYER task must exist */
void register_denki_wave_contacts(DenkiWave *wave);

#endif
