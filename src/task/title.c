#include "task/stage.h"
#include "menu/logo.h"
#include "task/trail.h"
#include "archives/requests.h"
#include "save/scene.h"
#include "task/transition.h"
#ifdef JGR_JP
#include "task/logo_script.h"
#endif
void scene_enter_logo_pages(Scene *);
void scene_start_logo_pages(Scene *);
void scene_wait_logo_pages(Scene *);
void scene_finish_logo_pages(Scene *);

void scene_enter_opening_logo(Scene *scene)
{
    enter_scene(SCENE_OPENING_LOGO);
    scene->step = scene_start_opening_logo;
}

void scene_start_opening_logo(Scene *scene)
{
    /* only the port has destroy_opening_logo, which releases the splash the
     * port adds */
#ifdef NONMATCHING
    create_task(&scene->task, update_opening_logo, draw_opening_logo, 0,
                destroy_opening_logo, sizeof(OpeningLogo), TASK_OPENING_LOGO,
                0);
#else
    create_task(&scene->task, update_opening_logo, draw_opening_logo, 0, 0,
                sizeof(OpeningLogo), TASK_OPENING_LOGO, 0);
#endif
    scene->step = scene_wait_opening_logo;
}

void scene_wait_opening_logo(Scene *scene)
{
    if (!find_task(TASK_OPENING_LOGO)) {
        show_loading_screen();
        scene->step = scene_finish_opening_logo;
    }
}

void scene_finish_opening_logo(Scene *scene)
{
    release_list_textures(TEXTURE_MENU);
    scene->step = scene_enter_title;
}

#if defined(JGR_JP) && defined(__MWERKS__)
/* &scripts[index], for scene_enter_title's START_TASK_WITH_ARG. scripts
 * must lie at the bottom of the frame. then, after the push of flags, SP
 * plus a word is its address. the two shifts by 2 multiply index by a
 * StagePair's 16 bytes. they lie on either side of the read of SP, as the
 * original orders them */
static inline TransitionStep *title_script(unsigned index)
{
    register unsigned sp;
    index <<= 2;
    /* clang-format off */
    asm {
        .set noreorder
        MOV R15, sp
        .set reorder
    }
    /* clang-format on */
    index <<= 2;
    sp += sizeof(unsigned);
    index += sp;
    return (TransitionStep *)index;
}
#endif

void scene_enter_title(Scene *scene)
{
    if (!find_task(TASK_TRANSITION)) {
#ifdef JGR_JP
        if (scene->selection.sequence >= STAGE_BANTAM) {
            StagePair scripts[] = {
                {{LOAD_STAGE, STAGE_BANTAM}, {TRANSITION_END, 0}},
                {{LOAD_STAGE, STAGE_GRIND_SQUARE}, {TRANSITION_END, 0}}};
            /* STAGE_BANTAM is an int already, so the cast changes nothing */
            unsigned index = scene->selection.sequence - (int)STAGE_BANTAM;
#ifdef __MWERKS__
            START_TASK_WITH_ARG(&scene->task, transition_update,
                                transition_draw, transition_init,
                                transition_destroy, sizeof(Transition),
                                TASK_TRANSITION, title_script(index), 0);
#else
            CREATE_TRANSITION(&scene->task, scripts[index]);
#endif
        }
#else
        if (scene->selection.sequence == STAGE_BANTAM) {
            TransitionStep script[] = {{LOAD_STAGE, STAGE_BANTAM},
                                       {TRANSITION_END, 0}};
            CREATE_TRANSITION(&scene->task, script);
        }
#endif
        enter_scene(SCENE_TITLE);
        scene->step = scene_wait_title_assets;
    }
}

void scene_wait_title_assets(Scene *scene)
{
    if (!find_task(TASK_TRANSITION)) {
        release_list_textures(TEXTURE_MENU);
        scene->step = scene_begin_attract;
    }
}

void scene_begin_attract(Scene *scene)
{
    scene->step = scene_choose_attract_skater;
}

void scene_leave_title(Scene *scene)
{
    if (scene->next_task == TASK_ATTRACT) {
        release_list_textures(TEXTURE_TITLE);
        release_list_textures(TEXTURE_FONT3D);
        scene->step = scene_choose_attract_skater;
    } else if (scene->next_task == TASK_GARAGE) {
        release_list_textures(TEXTURE_RELEASE_ALL);
        request_trail_clear();
        scene->step = scene_load_garage;
    } else if (scene->next_task == TASK_SAVE_DIALOG) {
        release_list_textures(TEXTURE_RELEASE_ALL);
        request_trail_clear();
        scene->step = scene_prepare_load;
    } else if (scene->next_task == TASK_LOGO_PAGES) {
        release_list_textures(TEXTURE_TITLE);
        release_list_textures(TEXTURE_SCENE);
        request_trail_clear();
        scene->step = scene_enter_logo_pages;
    } else {
        release_list_textures(TEXTURE_RELEASE_ALL);
        request_trail_clear();
        /* the original loops forever on any other next_task, and the port
         * reloads the title */
#ifdef NONMATCHING
        scene->step = scene_load_title;
#else
        for (;;) {
        }
#endif
    }
}

void scene_enter_logo_pages(Scene *scene)
{
    enter_scene(SCENE_LOGO_PAGES);
    scene->step = scene_start_logo_pages;
}

void scene_start_logo_pages(Scene *scene)
{
    create_task(&scene->task, update_logo_pages, draw_logo_pages,
                init_logo_pages, 0, sizeof(LogoPages), TASK_LOGO_PAGES, 0);
    scene->step = scene_wait_logo_pages;
}

void scene_wait_logo_pages(Scene *scene)
{
    if (!find_task(TASK_LOGO_PAGES)) {
        scene->step = scene_finish_logo_pages;
    }
}

void scene_finish_logo_pages(Scene *scene)
{
    release_list_textures(TEXTURE_FONT3D);
    scene->step = scene_load_mission;
}
