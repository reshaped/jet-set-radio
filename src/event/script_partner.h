#ifndef JGR_SCRIPT_PARTNER_H
#define JGR_SCRIPT_PARTNER_H

#include "event/script_player.h"

enum { PARTNER_PING_PONG_PATH = 1 };

typedef struct {
    Task task;
    int state, next_state;
    unsigned flags;
    int skater;
    Vec3 position;
    Angles rotation;
    Vec3 scale;
    TextureList *texture;
    Model *model, *shadow;
    Motion *motion, *previous;
    int motion_id;
    KeyMotion *path;
    float frame, previous_frame, path_frame;
    float blend_frames;
    SoundEffect *sound;
    int sound_ticks;
    float accessory_matrix[4][4];
    signed char accessory;
    int reserved;
    Model *extra_model;
    Motion *extra_motion;
    TextureList *extra_texture;
    float extra_frame;
    Motion *pose; /* the one-frame pose the body draws, filled each tick */
    signed char forward;
} ScriptPartner;

/* the partner, a child of the camera parent, or null when there is none */
extern ScriptPartner *script_partner;

/* the skater a partner selector names. 1 through 14 each name one. any other
 * gives the scene's selected skater, or SKATER_BEAT without a scene */
int script_partner_id(int selector);

/* make the partner the skater the mission record's partner selector names,
 * starting in SCRIPT_IDLE_CLIP */
void init_script_partner(ScriptPartner *partner);
void destroy_script_partner(ScriptPartner *partner);
void update_script_partner(ScriptPartner *partner);
void draw_script_partner(ScriptPartner *partner);
/* 1 when motion_id, the last clip selected by number, takes the alternate
 * model */
int partner_clip_is_alternate(ScriptPartner *partner);
/* select clip id by number. the outgoing clip and its frame become the next
 * blend's source. during a blend, that frame is 0 */
void select_partner_motion(ScriptPartner *partner, int id);
/* select motion itself. the outgoing clip and its frame become the next
 * blend's source, even during a blend. motion_id keeps the last clip selected
 * by number, and the blend's curve follows it */
void select_partner_clip(ScriptPartner *partner, Motion *motion);
int script_partner_blending(ScriptPartner *partner);
void blend_script_partner(ScriptPartner *partner, int next_state);
/* blend into clip id over duration frames, at 30 a second. a loop then
 * repeats the clip. a hold plays it once, then blends to SCRIPT_IDLE_CLIP. the
 * _clip forms take the clip itself. they draw the normal model when standard
 * is nonzero, and the alternate one when it is 0 */
/* @bug a hold's blend to SCRIPT_IDLE_CLIP starts from the held clip's first
 * frame, not the frame it ended on */
void hold_script_partner(int id, float duration);
void hold_script_partner_clip(Motion *clip, int standard, float duration);
void loop_script_partner(int id, float duration);
void loop_script_partner_clip(Motion *clip, int standard, float duration);
void set_partner_accessory(ScriptPartner *partner, int index);
void sample_script_partner(ScriptPartner *partner);

void create_script_partner(void);
/* stop any path, and put the partner at (x, y, z) in SCRIPT_IDLE_CLIP. the
 * position, path, hold and loop commands need a partner. the others do
 * nothing without one */
void position_script_partner(float x, float y, float z);
/* start the partner on path. it follows path once and keeps its last
 * transform. path must stay valid while the partner follows it */
void set_script_partner_path(KeyMotion *path);
/* start the partner on path. it follows path to its end and back, for good.
 * path must stay valid while the partner follows it */
void set_script_partner_ping_pong_path(KeyMotion *path);
/* play sound id from its bank in script_partner_banks, at the partner. id
 * must be below SCRIPT_SOUNDS. the sound follows the partner for ticks ticks,
 * or for good when ticks is 0 or less. a sound that starts replaces the
 * partner's last one */
void play_script_partner_sound(int id, int ticks);
void change_partner_accessory(int index);
void clear_script_partner(void);

#endif
