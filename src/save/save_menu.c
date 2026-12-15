#include "sound/music.h"
#include "timing.h"
#include "runtime.h"
#include "draw/screen.h"
#include "motion/angles.h"
#include "task/factories.h"
#include "draw/matrix.h"
#include "menu/menu_render.h"
#include "draw/fade.h"
#include "menu/garage_menu.h"
#include "input/input.h"
#include "save/models.h"
#include "save/scene.h"
#include "save/menu_input.h"
#ifdef NONMATCHING
#include "midpoint.h"
#endif

enum { TAB_SAVE, TAB_RECORDS, TAB_SETTINGS, TAB_COUNT };

/* the menu's fades run between the screen and opaque black, at FADE_STEP. a
 * negative step fades the black away */
#define FADE_BLACK 0xff000000
#define FADE_STEP (SCREEN_FADE_STEP * MOTION_STEP)

/* the garage's save menu. its tabs open the save dialog, the records menu and
 * the options menu. dialog is the task the open tab made, or 0 */
typedef struct {
    Task task;
    unsigned state;
    int selection;
    Vec3 position;
    float scale, frame;
    Task *dialog;
    FadeTask *fade;
} SaveMenu;

enum {
    SAVE_MENU_START,
    SAVE_MENU_FADE_IN,
    SAVE_MENU_SELECT,
    SAVE_MENU_FILES,
    SAVE_MENU_INTRO,
    SAVE_MENU_RETURN,
    SAVE_MENU_RECORDS = 7,
    SAVE_MENU_SETTINGS,
    SAVE_MENU_FADE_OUT,
    SAVE_MENU_CLOSE,
    SAVE_MENU_EXIT
};

static int previous_angle;
static float previous_length;

void update_save_menu(SaveMenu *);
void draw_save_menu(SaveMenu *);
void init_save_menu(SaveMenu *);
void destroy_save_menu(SaveMenu *);

#ifdef NONMATCHING
static void update_save_menu_cb(Task *task)
{
    update_save_menu((SaveMenu *)task);
}

static void draw_save_menu_cb(Task *task)
{
    draw_save_menu((SaveMenu *)task);
}

static void init_save_menu_cb(Task *task)
{
    init_save_menu((SaveMenu *)task);
}

static void destroy_save_menu_cb(Task *task)
{
    destroy_save_menu((SaveMenu *)task);
}
#endif

Task *create_save_menu(Task *parent)
{
#ifdef NONMATCHING
    return create_task(parent, update_save_menu_cb, draw_save_menu_cb,
                       init_save_menu_cb, destroy_save_menu_cb,
                       sizeof(SaveMenu), TASK_SAVE_MENU, 0);
#else
    return create_task(
        parent, (TaskCallback)update_save_menu, (TaskCallback)draw_save_menu,
        (TaskCallback)init_save_menu, (TaskCallback)destroy_save_menu,
        sizeof(SaveMenu), TASK_SAVE_MENU, 0);
#endif
}

void init_save_menu(SaveMenu *menu)
{
    menu->state = SAVE_MENU_START;
    menu->selection = TAB_SAVE;
    menu->scale = 1.0F;
    menu->position.x = 0.0F;
    menu->position.y = 0.0F;
    menu->position.z = -44.0F;
    menu->frame = 0.0F;
    menu->dialog = 0;
    menu->fade = 0;
}

#pragma opt_common_subs off
void update_save_menu(SaveMenu *menu)
{
    int angle = sticks[0].angle;
    float length = sticks[0].length;

    switch (menu->state) {
    case SAVE_MENU_START:
        menu->fade = (FadeTask *)create_fade_task(&menu->task);
        begin_fade(menu->fade, FADE_BLACK, -FADE_STEP);
        menu->state = SAVE_MENU_FADE_IN;
        previous_angle = 0;
        previous_length = 0;
        menu->frame = 0;
        break;
    case SAVE_MENU_FADE_IN:
        if (!get_fade_state(menu->fade)) {
            menu->state = SAVE_MENU_INTRO;
            delete_task_reparent_child((Task *)menu->fade);
        }
        menu->frame = 0;
        break;
    case SAVE_MENU_SELECT:
        if (buttons[0].pressed & PAD_A) {
            switch (menu->selection) {
            case TAB_SAVE:
                menu->state = SAVE_MENU_FILES;
                break;
            case TAB_RECORDS:
                menu->state = SAVE_MENU_RECORDS;
                break;
            case TAB_SETTINGS:
                menu->state = SAVE_MENU_SETTINGS;
                break;
            }
            PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
        } else if ((buttons[0].pressed & PAD_B) ||
                   (buttons[0].pressed & PAD_START)) {
            menu->fade = (FadeTask *)create_fade_task(&menu->task);
            begin_fade(menu->fade, FADE_BLACK, FADE_STEP);
            menu->state = SAVE_MENU_FADE_OUT;
            PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
        } else if (MENU_UP(angle, length, previous_angle, previous_length)) {
            if (--menu->selection < TAB_SAVE) {
                menu->selection = TAB_SETTINGS;
            }
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        } else if (MENU_DOWN(angle, length, previous_angle, previous_length)) {
            if (++menu->selection == TAB_COUNT) {
                menu->selection = TAB_SAVE;
            }
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        }
        break;
    case SAVE_MENU_FILES:
        if (!menu->dialog) {
            menu->dialog = create_save_dialog(&menu->task, MODE_SAVE);
        } else if (!find_task(TASK_SAVE_DIALOG)) {
            menu->dialog = 0;
            menu->frame = 0;
            menu->state = SAVE_MENU_RETURN;
        } else if (buttons[0].pressed & PAD_START) {
#ifdef NONMATCHING
            SaveTask *dialog = (SaveTask *)find_task(TASK_SAVE_DIALOG);
            unsigned state = dialog ? dialog->state : CARD_LEAVE;
            if (dialog && (state == CARD_CHOOSE_SLOT || state == CARD_CONFIRM ||
                           state == SAVE_SHOW_RESULT)) {
                dialog->state = CARD_LEAVE;
                menu->dialog = 0;
                menu->fade = (FadeTask *)create_fade_task(&menu->task);
                begin_fade(menu->fade, FADE_BLACK, FADE_STEP);
                menu->state = SAVE_MENU_CLOSE;
                PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
            }
#else
            unsigned state = ((SaveTask *)find_task(TASK_SAVE_DIALOG))->state;
            if (state == CARD_CHOOSE_SLOT || state == CARD_CONFIRM ||
                state == SAVE_SHOW_RESULT) {
                menu->dialog = 0;
                menu->fade = (FadeTask *)create_fade_task(&menu->task);
                begin_fade(menu->fade, FADE_BLACK, FADE_STEP);
                menu->state = SAVE_MENU_CLOSE;
                PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
            }
#endif
        }
        break;
    case SAVE_MENU_RECORDS:
        if (!menu->dialog) {
            menu->dialog = create_records_menu(&menu->task, 1);
        } else if (!find_task(TASK_RECORDS)) {
            menu->dialog = 0;
            menu->frame = 0;
            menu->state = SAVE_MENU_RETURN;
        } else if (buttons[0].pressed & PAD_START) {
            menu->fade = (FadeTask *)create_fade_task(&menu->task);
            begin_fade(menu->fade, FADE_BLACK, FADE_STEP);
            menu->state = SAVE_MENU_CLOSE;
            PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
        }
        break;
    case SAVE_MENU_SETTINGS:
        if (!menu->dialog) {
            menu->dialog = create_options_menu(&menu->task, 2);
        } else if (!find_task(TASK_OPTIONS)) {
            menu->dialog = 0;
            menu->frame = 0;
            menu->state = SAVE_MENU_RETURN;
            select_save_music();
        } else if (buttons[0].pressed & PAD_START) {
            menu->fade = (FadeTask *)create_fade_task(&menu->task);
            begin_fade(menu->fade, FADE_BLACK, FADE_STEP);
            menu->state = SAVE_MENU_CLOSE;
            select_save_music();
            PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
        }
        break;
    case SAVE_MENU_FADE_OUT:
        if (!get_fade_state(menu->fade)) {
            menu->state = SAVE_MENU_EXIT;
        }
        break;
    case SAVE_MENU_CLOSE:
        if (!get_fade_state(menu->fade)) {
            if (menu->dialog) {
                delete_task(menu->dialog);
                menu->dialog = 0;
            }
            menu->state = SAVE_MENU_EXIT;
        }
        break;
    case SAVE_MENU_EXIT:
        set_garage_selection(GARAGE_CAROUSEL);
        break;
    }
    menu->frame += MOTION_STEP;
    previous_angle = angle;
    previous_length = length;
    menu->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(menu->task.matrix));
}

#pragma opt_common_subs reset
void draw_save_menu(SaveMenu *menu)
{
    RenderScreen screen;
    View view;
    float matrix[4][4];

    init_game_screen(&screen, 450, 320, 240);
    njSetScreen(&screen);
    njGetMatrix(MATRIX_ARG(matrix));
    njInitView(&view);
    njSetView(&view);
    njControl3D(0);
    njCnkSetEasyLight(1.0F, 1.0F, 1.0F);
    njCnkSetEasyLightIntensity(1.0F, 0.5F);
    njCnkSetEasyLightColor(1.0F, 1.0F, 1.0F);
    njPushMatrix(0);
    translate(menu->position.x, menu->position.y, menu->position.z);
    scale_matrix(menu->scale, menu->scale, menu->scale);
    if (menu->state != SAVE_MENU_INTRO && menu->state != SAVE_MENU_START &&
        menu->state != SAVE_MENU_FADE_IN) {
        animate_loop(option_title_models, option_title_motions, menu->frame);
    }

    switch (menu->state) {
    case SAVE_MENU_START:
    case SAVE_MENU_FADE_IN:
        break;
    case SAVE_MENU_INTRO:
        if (animate_once(option_intro_models, option_intro_motions,
                         menu->frame) == 1) {
#ifdef NONMATCHING
            if (!port_is_midpoint()) {
                menu->state = SAVE_MENU_SELECT;
            }
#else
            menu->state = SAVE_MENU_SELECT;
#endif
        }
        break;
    case SAVE_MENU_RETURN:
        if (animate_once(option_entry_models, option_entry_motions,
                         menu->frame) == 1) {
#ifdef NONMATCHING
            if (!port_is_midpoint()) {
                menu->state = SAVE_MENU_SELECT;
            }
#else
            menu->state = SAVE_MENU_SELECT;
#endif
        }
        break;
    case SAVE_MENU_SELECT:
        animate_loop(option_label_models, option_label_motions, menu->frame);
        animate_selection(option_select_models, option_select_motions,
                          menu->frame, menu->selection);
        break;
    }
    njPopMatrix(1);
    njSetMatrix(0, MATRIX_ARG(matrix));
    init_game_screen(&screen, 450, 320, 240);
    njSetScreen(&screen);
}

void destroy_save_menu(SaveMenu *menu)
{
}
