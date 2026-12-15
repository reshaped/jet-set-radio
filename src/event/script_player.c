#include "timing.h"
#include "event/script_effect_table.h"
#include "event/script_player.h"
#include "camera/camera_parent.h"
#include "effect/player_effect_assets.h"

ScriptPlayer *script_player;

void create_script_player(void)
{
    Task *parent = find_task(camera_parent_id());
    int id = find_free_script_task_id();
    script_player = (ScriptPlayer *)create_task(
        parent, (TaskCallback)update_script_player,
        (TaskCallback)draw_script_player, (TaskCallback)init_script_player,
        (TaskCallback)destroy_script_player, sizeof(ScriptPlayer), id,
        TASK_WHEN_BUSY);
}

void position_script_player(float x, float y, float z)
{
    ScriptPlayer *player = script_player;
    player->path = 0;
    player->path_frame = 0.0F;
    player->frame = 0.0F;
    player->position.x = x;
    player->position.y = y;
    player->position.z = z;
    player->state = SKATER_LOOP;
    select_player_motion(player, SCRIPT_IDLE_CLIP);
}

void set_script_player_path(KeyMotion *path)
{
    ScriptPlayer *player = script_player;
    player->path = path;
    player->path_frame = 0.0F;
}

#define PLAYER_MODELS(mode)                                                    \
    current_player_models(mode, &script_player->model, &script_player->shadow, \
                          &script_player->texture)

#define PLAYER_TRANSITION(name, next)                                          \
    void name(int id, float duration)                                          \
    {                                                                          \
        ScriptPlayer *player = script_player;                                  \
        player->blend_frames = duration / MOTION_STEP;                         \
        select_player_motion(script_player, id);                               \
        player->frame = 0.0F;                                                  \
        if (player_clip_is_alternate(script_player))                           \
            PLAYER_MODELS(PLAYER_MODEL_ALTERNATE);                             \
        else                                                                   \
            PLAYER_MODELS(PLAYER_MODEL_NORMAL);                                \
        blend_script_player(player, next);                                     \
    }                                                                          \
    void name##_clip(Motion *clip, int alternate, float duration)              \
    {                                                                          \
        ScriptPlayer *player = script_player;                                  \
        player->blend_frames = duration / MOTION_STEP;                         \
        select_player_clip(script_player, clip);                               \
        player->frame = 0.0F;                                                  \
        if (alternate)                                                         \
            PLAYER_MODELS(PLAYER_MODEL_ALTERNATE);                             \
        else                                                                   \
            PLAYER_MODELS(PLAYER_MODEL_NORMAL);                                \
        blend_script_player(player, next);                                     \
    }

PLAYER_TRANSITION(hold_script_player, SKATER_HOLD)
PLAYER_TRANSITION(loop_script_player, SKATER_LOOP)

void apply_script_player_pose(void)
{
    Angles rotation = script_pose_rotation;
    ScriptPlayer *player = script_player;
    if (player) {
        /* the root track's rotation keys are an x, y and z short for each
         * frame */
        short *angles = player->motion->tracks[0].rotations;
        int frame = (int)player->frame;
        if (angles) {
            rotation.x = 0;
            rotation.y = angles[(frame << 1) + (unsigned)frame + 1];
            rotation.z = 0;
        }
        rotation.x += player->rotation.x;
        rotation.y += player->rotation.y;
        rotation.z += player->rotation.z;
        place_player_in_pose(&player->position, &rotation, player->motion,
                             player->frame, 0.0F);
    }
}

void request_script_player_pose(void)
{
    set_camera_cleanup_flags(CAM_CLEANUP_PLAYER_POSE);
}

void show_script_player_effect(void)
{
    ScriptPlayer *player = script_player;
    player->effect_frame = 0.0F;
    player_effect_assets(EFFECT_SPRAY, &script_player->effect_model,
                         &script_player->effect_texture,
                         &script_player->effect_motion);
    player->flags |= SKATER_SHOW_EFFECT;
}

void hide_script_player_effect(void)
{
    ScriptPlayer *player = script_player;
    script_player->effect_model = 0;
    script_player->effect_texture = 0;
    player->flags &= ~SKATER_SHOW_EFFECT;
}
