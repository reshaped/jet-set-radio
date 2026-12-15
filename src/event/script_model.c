#include "event/script_model.h"

ScriptModel *script_models[SCRIPT_ACTORS];

void create_script_model(int slot, Model *model, TextureList *textures,
                         unsigned flags)
{
    Task *parent = find_task(camera_parent_id());
    int id = find_free_script_task_id();
#ifdef NONMATCHING
    if ((unsigned)slot >= SCRIPT_ACTORS || id < 0) {
        return;
    }
    clear_script_model(slot);
#endif
    ScriptModel *item = (ScriptModel *)create_task(
        parent, (TaskCallback)update_script_model,
        (TaskCallback)draw_script_model, (TaskCallback)init_script_model,
        (TaskCallback)destroy_script_model, sizeof(ScriptModel), id,
        TASK_WHEN_BUSY);
#ifdef NONMATCHING
    if (!item) {
        return;
    }
    item->slot = slot;
    flags &= ~MODEL_KEYS;
#endif
    item->flags = flags;
    item->model = model;
    item->textures = textures;
    item->sound = 0;
    item->sound_ticks = 0;
    script_models[slot] = item;
}

void position_script_model(int slot, float x, float y, float z)
{
    ScriptModel *item = script_model_at(slot);
#ifdef NONMATCHING
    if (!item) {
        return;
    }
#endif
    item->position.x = x;
    item->position.y = y;
    item->position.z = z;
}

void set_script_model_path(int slot, KeyMotion *path, float frame)
{
    ScriptModel *item = script_model_at(slot);
#ifdef NONMATCHING
    if (!item) {
        return;
    }
#endif
    item->path = path;
    item->path_frame = frame;
}

static inline void start_model_motion(int slot, Motion *motion, float frame,
                                      int mode)
{
    ScriptModel *item = script_model_at(slot);
#ifdef NONMATCHING
    if (!item || !motion) {
        return;
    }
    item->keys = 0;
    item->flags &= ~MODEL_KEYS;
#endif
    item->motion = motion;
    item->frame = frame;
    item->state = mode;
}

void play_script_model_once(int slot, Motion *motion)
{
    start_model_motion(slot, motion, 0.0F, ACTOR_ONCE);
}

void set_script_model_motion(int slot, Motion *motion)
{
    start_model_motion(slot, motion, 0.0F, MODEL_PLAY_TO_RESET);
}

void set_script_model_keys(int slot, KeyMotion *motion)
{
    ScriptModel *item = script_model_at(slot);
#ifdef NONMATCHING
    if (!item || !motion) {
        return;
    }
    item->motion = 0;
#endif
    item->keys = motion;
    item->frame = 0.0F;
    item->flags |= MODEL_KEYS;
    item->state = MODEL_PLAY_TO_RESET;
}

void loop_script_model_motion(int slot, Motion *motion)
{
    start_model_motion(slot, motion, 0.0F, ACTOR_LOOP);
}

void seek_script_model_motion(int slot, Motion *motion, float frame)
{
    start_model_motion(slot, motion, frame, ACTOR_SEEK);
}
