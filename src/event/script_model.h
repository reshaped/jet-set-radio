#ifndef JGR_SCRIPT_MODEL_H
#define JGR_SCRIPT_MODEL_H

#include "event/script_actor.h"

/* the state set_script_model_motion and set_script_model_keys start. a model
 * in it plays its keys, or else its motion, once and goes still at frame 0.
 * it shares ACTOR_HOLD's value, not its meaning */
enum { MODEL_PLAY_TO_RESET = ACTOR_HOLD };

/* draw_script_model draws by the first of MODEL_SIMPLE, MODEL_SHADOW and
 * MODEL_LIT that is set. with none set, the camera's cell lights the model.
 * MODEL_KEYS must be clear at creation: set_script_model_keys sets it */
enum {
    MODEL_LIT = 2,
    MODEL_SHADOW = 4,
    MODEL_SIMPLE = 8,
    MODEL_KEYS = 32,
    MODEL_CYCLE_TEXTURES = 64
};

typedef struct {
    Task task;
    unsigned flags;
    int state, slot;
    Vec3 position;
    Angles rotation;
    Vec3 scale;
    TextureList *textures;
    Model *model;
    Motion *motion;
    KeyMotion *keys, *path;
    float frame, path_frame;
    SoundEffect *sound;
    int sound_ticks;
    float texture_frame, texture_interval;
} ScriptModel;

/* each script model by the slot create_script_model put it in, or null.
 * these slots are not script_actors' */
extern ScriptModel *script_models[SCRIPT_ACTORS];

#ifdef NONMATCHING
static inline ScriptModel *script_model_at(int slot)
{
    if ((unsigned)slot >= SCRIPT_ACTORS) {
        return 0;
    }
    return script_models[slot];
}
#else
#define script_model_at(slot) (script_models[slot])
#endif

void init_script_model(ScriptModel *item);
void update_script_model(ScriptModel *item);
void draw_script_model(ScriptModel *item);
void destroy_script_model(ScriptModel *item);
/* move each of list's names one place toward the front, and the first to the
 * end, steps times. list must hold a name when steps is positive */
void rotate_script_textures(TextureList *list, int steps);

/* create a script model in slot that draws model with textures. the slot's
 * last model stays live in the original, and the port deletes it. model and
 * textures must outlive the script model. cycling rotates the names of
 * textures in place */
void create_script_model(int slot, Model *model, TextureList *textures,
                         unsigned flags);
/* position, path, motion and keys commands need a model in slot. the others
 * do nothing on an empty slot */
void position_script_model(int slot, float x, float y, float z);
/* start the model in slot on path at frame. it follows path once from there,
 * and keeps its last transform. path must stay valid while the model follows
 * it */
void set_script_model_path(int slot, KeyMotion *path, float frame);
void play_script_model_once(int slot, Motion *motion);
void set_script_model_motion(int slot, Motion *motion);
void set_script_model_keys(int slot, KeyMotion *motion);
void loop_script_model_motion(int slot, Motion *motion);
void seek_script_model_motion(int slot, Motion *motion, float frame);
/* play sample effect of bank at the model. the sound follows the model for
 * ticks ticks, or for good when ticks is 0 or less. a sound that starts
 * replaces the model's last one */
void play_script_model_sound(int slot, int bank, int effect, int ticks);
/* play script_model_effects[id], as play_script_model_sound plays a sample.
 * id must be below SCRIPT_MODEL_EFFECTS */
void play_script_model_effect(int slot, int id, int ticks);
/* rotate the model's texture names one place every interval frames, at 30
 * frames a second */
void cycle_script_model_textures(int slot, int interval);
void clear_script_model(int slot);

#endif
