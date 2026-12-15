#include "timing.h"
#include "draw/chunk_light.h"
#include "draw/ninja_state.h"
#include "event/script_model.h"
#include "camera/camera.h"
#include "draw/matrix.h"
#include "motion/key_draw.h"

void cycle_script_model_textures(int slot, int interval)
{
    ScriptModel *item = script_model_at(slot);
    if (item) {
        item->flags |= MODEL_CYCLE_TEXTURES;
        item->texture_interval = interval;
    }
}

void clear_script_model(int slot)
{
#if defined(NONMATCHING) || defined(JGR_EU) || defined(JGR_JP)
    if (!script_model_at(slot)) {
        return;
    }
    delete_task(&script_models[slot]->task);
    script_models[slot] = 0;
#else
    /* @bug the US release leaves the slot naming the model it deletes */
    delete_task(&script_models[slot]->task);
#endif
}

void init_script_model(ScriptModel *item)
{
    item->state = ACTOR_NEW;
    item->motion = 0;
    item->keys = 0;
    item->frame = 0.0F;
    item->path = 0;
    item->path_frame = 0.0F;
    item->position.x = 0.0F;
    item->position.y = 0.0F;
    item->position.z = 0.0F;
    item->rotation.x = 0;
    item->rotation.y = 0;
    item->rotation.z = 0;
    item->scale.x = 1.0F;
    item->scale.y = 1.0F;
    item->scale.z = 1.0F;
    item->texture_frame = 0.0F;
    item->texture_interval = MOTION_STEP;
}

static inline void play_motion(ScriptModel *item)
{
    item->frame += MOTION_STEP;
    if (item->frame >= item->motion->frames + -1.0F) {
        item->frame = 0.0F;
        item->state = ACTOR_STILL;
    }
}

static inline void loop_motion(ScriptModel *item)
{
    item->frame += MOTION_STEP;
    if (item->frame >= item->motion->frames + -1.0F) {
        item->frame = 0.0F;
    }
}

void update_script_model(ScriptModel *item)
{
    njPushMatrix(0);
    if (item->path) {
        sample_script_position(item->path, &item->position, item->path_frame);
        sample_script_rotation(item->path, &item->rotation, item->path_frame);
        sample_script_scale(item->path, &item->scale, item->path_frame);
        item->path_frame += MOTION_STEP;
        if (item->path_frame > item->path->frames + -1.0F) {
            item->path_frame = 0.0F;
            item->path = 0;
        }
    }
    if (item->sound) {
        --item->sound_ticks;
        if (item->sound_ticks < 0) {
            delete_task(&item->sound->task);
            item->sound = 0;
        } else {
            position_effect(item->sound, &item->position);
        }
    }
    if (item->flags & MODEL_CYCLE_TEXTURES) {
        item->texture_frame += MOTION_STEP;
        if (item->texture_frame >= item->texture_interval) {
            rotate_script_textures(item->textures, 1);
            item->texture_frame = 0.0F;
        }
    }
    switch (item->state) {
    case ACTOR_NEW:
        item->state = ACTOR_STILL;
        break;
    case ACTOR_STILL:
        break;
    case ACTOR_ONCE:
        play_motion(item);
        break;
    case MODEL_PLAY_TO_RESET:
        if (item->flags & MODEL_KEYS) {
            item->frame += MOTION_STEP;
            if (item->frame >= item->keys->frames + -1.0F) {
                item->flags &= ~MODEL_KEYS;
#ifdef NONMATCHING
                item->keys = 0;
#endif
                item->frame = 0.0F;
                item->state = ACTOR_STILL;
            }
        } else {
            play_motion(item);
        }
        break;
    case ACTOR_LOOP:
        loop_motion(item);
        break;
    case ACTOR_SEEK:
        loop_motion(item);
        break;
    }
    njTranslateEx(&item->position);
    njRotateEx(&item->rotation, 0);
    njScaleEx(&item->scale);
    item->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(item->task.matrix));
    njPopMatrix(1);
}

void draw_script_model(ScriptModel *item)
{
    njControl3D(0);
    if (item->textures) {
        njSetTexture(item->textures);
    }
    njPushMatrix(0);
    if (item->motion || item->keys) {
        if (item->flags & MODEL_KEYS) {
            if (item->flags & MODEL_SIMPLE) {
                njCnkSimpleDrawMotion(item->model, item->keys, item->frame);
            } else if (item->flags & MODEL_SHADOW) {
            } else if (item->flags & MODEL_LIT) {
                apply_camera_lighting();
                draw_key_motion(item->model, item->keys, item->frame);
            } else {
                select_camera_cell_light();
                njCnkEasyDrawMotion(item->model, item->keys, item->frame);
            }
        } else if (item->flags & MODEL_SIMPLE) {
            draw_motion(item->model, item->motion, item->frame, MESH_SIMPLE);
        } else if (item->flags & MODEL_SHADOW) {
            draw_motion(item->model, item->motion, item->frame, MESH_MODIFIER);
        } else if (item->flags & MODEL_LIT) {
            apply_camera_lighting();
            draw_motion(item->model, item->motion, item->frame, MESH_TOON);
        } else {
            select_camera_cell_light();
            draw_motion(item->model, item->motion, item->frame, MESH_EASY);
        }
    } else {
        if (item->flags & MODEL_SIMPLE) {
            njCnkSimpleDrawObject(item->model);
        } else if (item->flags & MODEL_SHADOW) {
            njCnkModDrawObject(item->model);
        } else if (item->flags & MODEL_LIT) {
            apply_camera_lighting();
            draw_toon_object(item->model);
        } else {
            select_camera_cell_light();
            njCnkEasyDrawObject(item->model);
        }
    }
    njPopMatrix(1);
}

void destroy_script_model(ScriptModel *item)
{
#ifdef NONMATCHING
    if (script_model_at(item->slot) == item) {
        script_models[item->slot] = 0;
    }
#elif defined(JGR_EU) || defined(JGR_JP)
    /* @bug the original never sets slot, which stays 0, so destroying any
     * model empties slot 0 */
    script_models[item->slot] = 0;
#endif
}
