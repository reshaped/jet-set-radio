#ifndef JGR_SCRIPT_ACTOR_H
#define JGR_SCRIPT_ACTOR_H

#include "archives/enemy_cache.h"
#include "sound/playback.h"

enum { SCRIPT_ACTORS = 30 };

/* a skater's accessory, extra_model, draws at joint ACCESSORY_JOINT and plays
 * that skater's extra motions. an accessory clip that ends switches to clip
 * ACCESSORY_LOOP, which repeats */
enum { ACCESSORY_JOINT = 11, ACCESSORY_LOOP = 2 };
/* an actor is ACTOR_NEW until its first update, which makes it ACTOR_STILL.
 * ACTOR_ONCE plays the motion once and goes still at frame 0. ACTOR_HOLD
 * stops on its last frame, and ACTOR_LOOP and ACTOR_SEEK repeat it */
enum { ACTOR_NEW, ACTOR_STILL, ACTOR_ONCE, ACTOR_HOLD, ACTOR_LOOP, ACTOR_SEEK };

typedef struct {
    Task task;
    int state, type, slot;
    Vec3 position;
    Angles rotation;
    Vec3 scale;
    TextureList *texture;
    Model *model, *shadow;
    int shadow_mode;
    Motion *motion;
    KeyMotion *path;
    float frame, path_frame;
    SoundEffect *sound;
    int sound_ticks;
    float accessory_matrix[4][4];
    signed char accessory;
    int reserved;
    Model *extra_model;
    Motion *extra_motion;
    TextureList *extra_texture;
    float extra_frame;
    int skater, variant; /* -1 unless the actor draws a skater's models */
} ScriptActor;

/* each actor by the slot create_script_actor put it in, or null */
extern ScriptActor *script_actors[SCRIPT_ACTORS];

#ifdef NONMATCHING
static inline ScriptActor *script_actor_at(int slot)
{
    if ((unsigned)slot >= SCRIPT_ACTORS) {
        return 0;
    }
    return script_actors[slot];
}
#else
#define script_actor_at(slot) (script_actors[slot])
#endif

int camera_parent_id(void);
/* a free ID from TASK_SCRIPT_FIRST through TASK_SCRIPT_LAST, or -1 when none
 * is free */
int find_free_script_task_id(void);
/* the skater a rival type draws as. for any other type, the original never
 * returns and the port returns -1 */
int actor_player_id(int type);
int is_rival_type(int type);
int actor_extrudes_shadow(int type);
int actor_shadow_faces_light(int type);
void set_actor_accessory(ScriptActor *actor, int index);
/* set actor up for type. in a mission with a partner, a rival actor draws its
 * skater's models and accessory. any other actor draws the models of its
 * type's enemy bank */
void init_script_actor(ScriptActor *actor, unsigned type);
void destroy_script_actor(Task *task);
void update_script_actor(ScriptActor *actor);
void draw_script_actor(ScriptActor *actor);

/* blend keys floor(frame) and floor(frame) + 1 of motion's first track into
 * *out, and return 1. return 0 and leave *out alone where the track has no
 * such keys, or none after floor(frame). frame must not be negative */
int sample_script_position(KeyMotion *motion, Vec3 *out, float frame);
int sample_script_rotation(KeyMotion *motion, Angles *out, float frame);
int sample_script_scale(KeyMotion *motion, Vec3 *out, float frame);

/* request type's enemy bank under the camera parent, and mark it pending. a
 * negative type, or one from ENEMY_BANK_COUNT on, is ignored. so is a rival
 * type in a mission with a partner, which draws player models */
void request_script_bank(int type);
/* create an actor of type in slot. the slot's last actor stays live in the
 * original, and the port deletes it. an actor whose models aren't resident
 * draws nothing */
void create_script_actor(int type, int slot);
/* position, path and motion commands need an actor in slot. the others do
 * nothing on an empty slot */
void position_script_actor(int slot, float x, float y, float z);
void set_script_actor_motion(int slot, Motion *motion);
/* start the actor in slot on path. it follows path once and keeps its last
 * transform. path must stay valid while the actor follows it */
void set_script_actor_path(int slot, KeyMotion *path);
void play_script_actor_once(int slot, Motion *motion);
void hold_script_actor_motion(int slot, Motion *motion);
void loop_script_actor_motion(int slot, Motion *motion);
void seek_script_actor_motion(int slot, Motion *motion, float frame);
/* play enemy sound code, as play_script_enemy_sound takes one, at the actor.
 * the sound follows the actor for ticks ticks, or for good when ticks is 0 or
 * less. a sound that starts replaces the actor's last one */
void play_script_actor_sound(int slot, int code, int ticks);
/* play sample effect of bank, as play_script_actor_sound plays a code */
void play_script_actor_bank_sound(int slot, int bank, int effect, int ticks);
void set_script_actor_accessory(int slot, int index);
void clear_script_actor(int slot);
ScriptActor *get_script_actor(int slot);
/* unmark every type request_script_bank has marked, for both polls */
void reset_script_banks(void);
/* unmark, in order, the types request_script_bank marked for this poll, up to
 * the first that isn't resident. return 0 at that one, or 1 once none is left.
 * the camera parent calls poll_script_banks_before_textures before an event's
 * textures load, and poll_script_banks_before_play before the event plays */
int poll_script_banks_before_textures(void);
int poll_script_banks_before_play(void);

#endif
