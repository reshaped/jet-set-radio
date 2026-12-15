#include "task/stage.h"
#include "vmu/vibration.h"
#include "sound/resources.h"
#include "menu/garage_menu.h"
#include "task/scene.h"
#include "task/trail.h"
#include "task/attract_readiness.h"
#include "text/text.h"
#include "task/queue.h"
#include "task/transition.h"
#include "vmu/lcd.h"
#include "input/input.h"
#include "system/system.h"
#include "sound/sound.h"
#include "game.h"
#include "save/settings.h"

/* a reset during one of these steps exits to the boot ROM. during
 * scene_wait_attract and scene_leave_attract, it does so only while
 * next_task is TASK_ATTRACT */
SceneStep reset_exit_steps[] = {scene_enter_opening_logo,
                                scene_start_opening_logo,
                                scene_wait_opening_logo,
                                scene_finish_opening_logo,
                                scene_load_opening,
                                scene_start_opening,
                                scene_wait_opening,
                                scene_finish_opening,
                                scene_load_title,
                                scene_start_logo,
                                scene_wait_logo,
                                scene_load_replay,
                                scene_enter_title,
                                scene_wait_title_assets,
                                scene_begin_attract,
                                scene_leave_title,
                                scene_choose_attract_skater,
                                scene_load_attract_mission,
                                scene_load_attract_set,
                                scene_load_attract_area,
                                scene_load_attract_skater,
                                scene_wait_attract_skater,
                                scene_start_attract,
                                scene_wait_attract,
                                scene_leave_attract,
                                0};

void njExitPrint(void);
void njExitTexture(void);
void njReleaseTextureAll(void);

void main_task_draw(MainTask *main)
{
}

void main_task_destroy(MainTask *main)
{
}

int reset_exits_game(void)
{
    Scene *scene = (Scene *)find_task(TASK_SCENE);
    if (scene) {
        SceneStep step = scene->step;
        SceneStep *p;
        for (p = reset_exit_steps; *p; ++p) {
            if (*p == step) {
                if ((step == scene_wait_attract ||
                     step == scene_leave_attract) &&
                    scene->next_task != TASK_ATTRACT) {
                    return 0;
                }
                return 1;
            }
        }
    }
    return 0;
}

void reset_game(MainTask *main)
{
    Scene *scene;
    stop_vibration();
    set_lcd_mode(LCD_DEFAULT);
    if (reset_exits_game()) {
        shutdown_task_system();
        njExitPrint();
        njExitTexture();
        free_resources();
        sbExitSystem();
        syBtExit();
        return;
    }

    scene = (Scene *)find_task(TASK_SCENE);
#ifdef NONMATCHING
    if (scene) {
        ++scene->selection.sequence;
        if (scene->selection.sequence == STAGE_FINAL) {
            scene->selection.sequence = STAGE_BANTAM;
        } else if (scene->selection.sequence > STAGE_BANTAM) {
            scene->selection.sequence = STAGE_SHIBUYA;
        }
        main->sequence = scene->selection.sequence;
    }
#else
    ++scene->selection.sequence;
    if (scene->selection.sequence == STAGE_FINAL) {
        scene->selection.sequence = STAGE_BANTAM;
    } else if (scene->selection.sequence > STAGE_BANTAM) {
        scene->selection.sequence = STAGE_SHIBUYA;
    }

    main->sequence = scene->selection.sequence;
#endif
    main->reset_requested = 0;
    request_enable = 1;
    request_resume = 1;
    request_end_busy = 1;
    clear_scene_slots();
    release_demo_textures(TEXTURE_ALL);
    clear_texture_flags(TEXTURE_ALL);
    release_list_textures(TEXTURE_RELEASE_ALL);
    release_batch_textures(BATCH_STAGE);
    njReleaseTextureAll();
#ifdef JGR_SETTINGS_TEXTURE
    settings_loaded = 0;
#endif
    request_trail_clear();
    stop_area_loading();
    delete_task(find_task(TASK_SCENE));
    clear_queues();
    set_text_font(TEXT_FONT_MAIN);
    reset_music_effects();
    reset_game_progress(2);
    garage_screen = GARAGE_STAGE_MAP;
    display_enabled = 1;
}

int input_active(void)
{
    if (PORT_A_ACTIVE()) {
        return 1;
    }
    return 0;
}
