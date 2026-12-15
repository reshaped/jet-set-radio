#include "timing.h"
#include "archives/buffers.h"
#include "menu/title.h"
#include "task/scene.h"
#include "event/attract.h"
#include "event/demo_replay.h"
#include "sound/playback.h"
#include "draw/sprites.h"
#include "input/input.h"

static TextureName attract_texture[1] = {{0, 0, 0}};
TextureList attract_textures = {attract_texture, 1};
static void *attract_images[] = {demo_buffer};
TextureBinding segalogo_02_textures[] = {{&attract_textures, attract_images},
                                         {0, 0}};
extern SpriteList *attract_label, *attract_prompt;

void init_attract(AttractTask *task, void *arg)
{
    Task *scene = find_task(TASK_SCENE);
    create_task_with_arg(&task->task, update_attract_sequence,
                         draw_attract_sequence, init_attract_sequence,
                         destroy_attract_sequence, sizeof(DemoReplay),
                         TASK_DEMO_REPLAY, arg, TASK_WHEN_DISABLED);
    create_task_with_arg(scene, update_title, draw_title, init_title, 0,
                         sizeof(TitleTask), TASK_TITLE, 0, 0);
    task->ticks = 0;
    task->visible = 1;
}

void update_attract(AttractTask *task)
{
    if (!find_task(TASK_DEMO_REPLAY)) {
        set_next_task(TASK_LOGO);
        delete_task(&task->task);
    } else if (find_task(TASK_TITLE)) {
        task->visible = 0;
    } else {
        Task *scene = find_task(TASK_SCENE);
        task->visible = 1;
        if (buttons[0].pressed & PAD_START) {
            create_task_with_arg(scene, update_title, draw_title, init_title, 0,
                                 sizeof(TitleTask), TASK_TITLE,
                                 (void *)TITLE_WAIT_START, 0);
            PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
        }
    }
    if (task->ticks < GAME_TICKS_PER_SECOND) {
        ++task->ticks;
    } else {
        task->ticks = 0;
    }
}

void draw_attract(AttractTask *task)
{
    if (task->visible) {
        position_sprites(attract_label, 0, 0, -1);
        draw_sprites(&attract_textures, attract_label);
        if (task->ticks < GAME_TICKS_PER_SECOND * 0.5F) {
            position_sprites(attract_prompt, 0, 0, -1);
            draw_sprites(&attract_textures, attract_prompt);
        }
    }
}
