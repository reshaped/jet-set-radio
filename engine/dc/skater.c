#if defined(DREAMCAST) && SHINE_SCENERY
#include <dc/render.h>
#include "camera/view_commands.h"
#include "enemy/enemy_group.h"
#include "game.h"
#include "player/player.h"
#include "player/player_input.h"
#include "task/draw.h"
#include "task/stage.h"
#include "shine_stage.h"

/* A caster may draw after the skater. Check the banks held for the
 * whole picture, including convoy and alternate helicopter users.
 * Benten-cho and Grind Square emit no city shadow volumes. */
static int paired_caster(int stage)
{
    _Static_assert(ENEMY_BANK_COUNT == ENEMY_ELECTRIC + 1 &&
                       ENEMY_TYPE_COUNT == ENEMY_HEAVY_HELICOPTER_ALT + 1,
                   "classify the new enemy's shadow before promoting skaters");
    int city_shadows = (stage == STAGE_SHIBUYA || stage == STAGE_KOGANE ||
                        stage == STAGE_BANTAM) &&
                       !shine_stage_baked_active();
    return city_shadows || enemy_bank_refs[ENEMY_TANK] ||
           enemy_bank_refs[ENEMY_HELICOPTER] ||
           enemy_bank_refs[ENEMY_HEAVY_HELICOPTER];
}

static int live_gameplay_stage(const Task **out_player)
{
    const Task *task = tasks[TASK_PLAYER];
    const Task *input = tasks[TASK_PLAYER_INPUT];
    if (!task || task->draw != (TaskCallback)draw_player || !input ||
        task->parent != input || INPUT(input)->setup.mode != INPUT_PAD ||
        !display_enabled || queue_disabled || queue_paused || queue_busy ||
        !tasks[TASK_PLAY] || !tasks[TASK_STAGE] || tasks[TASK_DEMO_REPLAY] ||
        tasks[TASK_REPLAY] || tasks[TASK_PAUSE_MENU] || tasks[TASK_RESULTS] ||
        !camera_task || camera_task != tasks[TASK_CAMERA] ||
        !is_player_view_task(camera_task)) {
        return -1;
    }
    int stage = shine_active_stage();
    switch (stage) {
    case STAGE_SHIBUYA:
    case STAGE_KOGANE:
    case STAGE_BENTEN:
    case STAGE_BANTAM:
    case STAGE_GRIND_SQUARE:
        break;
    default:
        return -1;
    }
    switch (get_play_state()) {
    case PLAY_STORY:
    case PLAY_JET_GRAFFITI:
    case PLAY_JET_TECHNIQUE:
    case PLAY_GANG_CHASE:
    case PLAY_TRICK_TRIAL:
    case PLAY_RACE:
    case PLAY_JET_CRUSH:
        if (out_player) {
            *out_player = task;
        }
        return stage;
    default:
        return -1;
    }
}

int skater_opaque_allowed(const struct Model *model)
{
    const Task *task = NULL;
    int stage = live_gameplay_stage(&task);
    if (!model || stage < 0 || ((const Player *)task)->model != model) {
        return 0;
    }
    return !paired_caster(stage) && opaque_list_direct();
}

int actors_opaque_allowed(void)
{
    int stage = live_gameplay_stage(NULL);
    return stage >= 0 && !paired_caster(stage) && opaque_list_direct();
}
#endif
