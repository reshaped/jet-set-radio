#include "task/scene.h"
#include "event/opening.h"
#include "graffiti/graffiti_reader.h"
#include "archives/requests.h"
#include "sound/stream.h"
#include "task/transition.h"
#include "vmu/lcd.h"
#include "task/factories.h"
#include "game.h"
#include "save/settings.h"

unsigned char opening_complete;

void scene_load_opening(Scene *scene)
{
    /* the GRF images at 0 and each GRAFFITI_PER_SIZE after: each graffiti
     * bank's first, then GRF_STAGE's */
    TransitionStep script[] = {{LOAD_GRAFFITI, 0},
                               {LOAD_GRAFFITI, GRAFFITI_PER_SIZE},
                               {LOAD_GRAFFITI, 2 * GRAFFITI_PER_SIZE},
                               {LOAD_GRAFFITI, 3 * GRAFFITI_PER_SIZE},
                               {LOAD_LOADING, 0},
                               {LOAD_LOGO, 1},
                               {LOAD_SOUND, 68},
                               {LOAD_SOUND, 63},
                               {LOAD_SOUND, 62},
                               {TRANSITION_END, 0}};
    enter_scene(SCENE_OPENING);
    reset_game_progress(0);
    if (!find_task(TASK_GRAFFITI_READER)) {
        graffiti_reader = create_graffiti_reader(&scene->task);
    }
    create_lcd(0);
    CREATE_TRANSITION(&scene->task, script);
    scene->step = scene_start_opening;
}

void scene_start_opening(Scene *scene)
{
    if (!find_task(TASK_TRANSITION)) {
        create_task(&scene->task, opening_update, opening_draw, opening_init,
                    opening_destroy, sizeof(Opening), TASK_OPENING, 0);
        scene->step = scene_wait_opening;
        display_enabled = 1;
    }
}

void scene_wait_opening(Scene *scene)
{
    if (!find_task(TASK_OPENING)) {
        scene->step = scene_finish_opening;
        set_lcd_mode(LCD_DEFAULT);
    }
}

void scene_finish_opening(Scene *scene)
{
    scene->step = scene_load_title;
    opening_complete = 1;
}

void scene_load_title(Scene *scene)
{
    TransitionStep script[] = {
        {LOAD_LOGO, 0}, {LOAD_TITLE, 0}, {TRANSITION_END, 0}};
    release_list_textures(TEXTURE_RELEASE_ALL);
    release_batch_textures(BATCH_STAGE);
    enter_scene(SCENE_TITLE_LOAD);
    CREATE_TRANSITION(&scene->task, script);
    select_music(MUSIC_STOP);
    scene->step = scene_start_logo;
}
