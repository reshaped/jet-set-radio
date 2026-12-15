#include "timing.h"
#include "task/sliding_panel.h"
#include "object/stage_play.h"
#include "event/demo_replay.h"
#include "event/letterbox.h"
#include "draw/fade.h"
#include "task/stage.h"
#include "game.h"

enum PanelLoadStep { PANEL_LOAD_REQUEST = 0, PANEL_LOAD_WAIT = 1 };

enum PanelCueStep {
    PANEL_CUE_NEXT = 0,
    PANEL_CUE_WAIT_PANEL = 1,
    PANEL_CUE_WAIT_TEXTURE = 2
};

#define FADE_START_SECONDS 305
#define CUE_FRAMES_PER_SECOND 30.0F
#define ROWS_PER_IMAGE 2

enum ReplayStep {
    REPLAY_LOAD_SECOND = 0,
    REPLAY_LOAD_LAST = 1,
    REPLAY_WAIT_LAST = 2,
    REPLAY_PLAY = 3
};

typedef struct {
    Task task;
    int step, transition;
    unsigned slot, index;
} ReplayTexture;

void init_replay_texture(Task *, void *);
void update_replay_texture(Task *);
void step_replay_panels(DemoReplay *replay);

#define LOAD_TEXTURE(replay, slot, index)                                      \
    create_task_with_arg(&(replay)->task, update_replay_texture, 0,            \
                         init_replay_texture, 0, sizeof(ReplayTexture),        \
                         TASK_REPLAY_TEXTURE,                                  \
                         (void *)(((slot) << 16) | (index)), 0)

void init_demo_replay(Task *task, void *arg)
{
    DemoReplay *replay = (DemoReplay *)task;
    replay->selection = arg;
    replay->entry = (ReplayEntry *)REPLAY_BUFFER;
    replay->step = REPLAY_LOAD_SECOND;
    replay->panel = game_replay_panels;
    replay->panel_state = PANEL_CUE_NEXT;
    replay->next_texture = 0;
    replay->slot = 0;
    replay->used[0] = 0;
    replay->used[1] = 0;
    replay->used[2] = 0;
    LOAD_TEXTURE(replay, 0, replay->next_texture++);
    ++replay->entry;
    replay->ticks = 0;
}

void destroy_demo_replay(Task *task)
{
    release_demo_textures(TEXTURE_ALL);
    hide_letterbox(1.0F / GAME_TICKS_PER_SECOND);
}

void update_demo_replay(Task *task)
{
    DemoReplay *replay = (DemoReplay *)task;
    switch (replay->step) {
    case REPLAY_LOAD_SECOND:
        if (!find_task(TASK_REPLAY_TEXTURE)) {
            prepare_transition(panel_capture_masks[0] | TEXTURE_SQUARE);
            LOAD_TEXTURE(replay, 1, replay->next_texture++);
            ++replay->step;
        }
        break;
    case REPLAY_LOAD_LAST:
        if (!find_task(TASK_REPLAY_TEXTURE)) {
            prepare_transition(panel_capture_masks[1] | TEXTURE_SQUARE);
            LOAD_TEXTURE(replay, 2, CREDITS_PANEL_COUNT - 1);
            ++replay->step;
        }
        break;
    case REPLAY_WAIT_LAST:
        if (!find_task(TASK_REPLAY_TEXTURE)) {
            prepare_transition(panel_capture_masks[2] | TEXTURE_SQUARE);
            ++replay->step;
        }
        break;
    case REPLAY_PLAY:
        step_replay_panels(replay);
        if (!find_task(TASK_PLAY)) {
            switch (replay->entry->action) {
            case REPLAY_END:
                replay->selection->replay_status = 0;
                delete_task(task);
                display_enabled = 1;
                break;
            case REPLAY_SKIP:
                ++replay->entry;
                break;
            default:
                create_task_with_arg(task, update_play_task, 0, init_demo_play,
                                     0, sizeof(PlayTask), TASK_PLAY,
                                     replay->selection, TASK_WHEN_DISABLED);
                ++replay->entry;
                break;
            }
        }
        break;
    }
    ++replay->ticks;
    if (replay->ticks == FADE_START_SECONDS * GAME_TICKS_PER_SECOND) {
        fade_screen(0xff000000, 1.0F / GAME_TICKS_PER_SECOND);
    }
}

void init_replay_texture(Task *task, void *arg)
{
    ReplayTexture *texture = (ReplayTexture *)task;
    texture->step = PANEL_LOAD_REQUEST;
    texture->slot = (unsigned)arg >> 16;
    texture->index = (unsigned)arg & 0xffff;
}

void update_replay_texture(Task *task)
{
    ReplayTexture *texture = (ReplayTexture *)task;
    switch (texture->step) {
    case PANEL_LOAD_REQUEST:
        texture->transition = start_texture_transition(
            panel_banks[texture->slot], texture->index);
        ++texture->step;
        break;
    case PANEL_LOAD_WAIT:
        if (!find_task(texture->transition)) {
            delete_task(task);
        }
        break;
    }
}

/* once a slot's image has shown by both its UV rows, the slot loads the
 * next credits image. after slot 0 the cues move to slot 1, and after any
 * other slot to slot 0 */
void step_replay_panels(DemoReplay *replay)
{
    const float ticks_per_frame = GAME_TICKS_PER_SECOND / CUE_FRAMES_PER_SECOND;
    switch (replay->panel_state) {
    case PANEL_CUE_NEXT:
        if (replay->panel->side == PANEL_END) {
            break;
        }
        if (replay->panel->side == PANEL_ADVANCE) {
            ++replay->panel_state;
            ++replay->panel;
        } else if (replay->panel->side == PANEL_SELECT_SLOT) {
            replay->slot = replay->panel->frame;
            ++replay->panel;
        } else if ((float)replay->panel->frame * ticks_per_frame <=
                   (float)replay->ticks) {
            start_panel(replay->panel->side,
                        (float)replay->panel->duration * ticks_per_frame,
                        replay->slot, replay->used[replay->slot]);
            ++replay->panel_state;
            ++replay->panel;
        }
        break;
    case PANEL_CUE_WAIT_PANEL:
        if (panel_direction() == PANEL_INACTIVE) {
            if (++replay->used[replay->slot] >= ROWS_PER_IMAGE) {
                LOAD_TEXTURE(replay, replay->slot, replay->next_texture++);
                ++replay->panel_state;
            } else {
                replay->panel_state = PANEL_CUE_NEXT;
            }
        }
        break;
    case PANEL_CUE_WAIT_TEXTURE:
        if (!find_task(TASK_REPLAY_TEXTURE)) {
            prepare_transition(panel_capture_masks[replay->slot] |
                               TEXTURE_SQUARE);
            replay->used[replay->slot] = 0;
            if (++replay->slot > 1) {
                replay->slot = 0;
            }
            replay->panel_state = PANEL_CUE_NEXT;
        }
        break;
    }
}
