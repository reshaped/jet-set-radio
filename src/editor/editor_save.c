#include "editor/editor_message.h"
#include "input/input.h"
#include "editor/editor_menu.h"
#include "editor/editor_save.h"
#include "menu/garage_menu.h"

void init_editor_save(Task *task)
{
    EditorSave *save = (EditorSave *)task;
    EditorMenu *menu = (EditorMenu *)find_task(TASK_EDITOR);

    if (menu) {
        save->target = menu->target;
        save->size = menu->size;
        editor_build_graffiti(save);
    } else {
        save->bytes = -1;
    }
    save->choice = EDITOR_YES;
    save->dialog = 0;
}

void update_editor_save(Task *task)
{
    EditorSave *save = (EditorSave *)task;
    EditorMenu *menu = (EditorMenu *)find_task(TASK_EDITOR);

    if (save->dialog) {
        if (!find_task(TASK_SAVE_DIALOG)) {
            save->dialog = 0;
            editor_set_menu_mode(EDITOR_MENU_START);
            delete_task(task);
        } else if (buttons[0].pressed & PAD_START) {
            set_garage_selection(GARAGE_LEAVE);
            PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
        }
        return;
    }
    if (menu) {
        save->target = menu->target;
        save->size = menu->size;
        if (save->bytes > 0) {
            editor_confirm_save(save);
        } else {
            editor_save_error(save);
        }
    }
}

void editor_confirm_save(EditorSave *save)
{
    if (buttons[0].pressed & PAD_LEFT) {
        save->choice = EDITOR_YES;
        PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
    } else if (buttons[0].pressed & PAD_RIGHT) {
        save->choice = EDITOR_NO;
        PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
    }
    if (buttons[0].pressed & PAD_A) {
        switch (save->choice) {
        case EDITOR_YES:
            editor_store_graffiti(save);
            PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
            return;
        case EDITOR_NO:
            editor_close_save(save);
            PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
            return;
        }
    }
    if (buttons[0].pressed & PAD_B) {
        if (save->choice == EDITOR_NO) {
            editor_close_save(save);
            PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
        } else {
            save->choice = EDITOR_NO;
        }
    }
}

void editor_save_error(EditorSave *save)
{
    if (buttons[0].pressed & PAD_A) {
        switch (save->choice) {
        case EDITOR_YES:
            editor_close_save(save);
            PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
            break;
        }
    }
}

void editor_close_save(EditorSave *save)
{
    EditorMenu *menu = (EditorMenu *)find_task(TASK_EDITOR);
    if (menu) {
        switch (menu->mode) {
        case EDITOR_MENU_SAVE_LETTERS:
            editor_set_menu_mode(EDITOR_MENU_LETTERS);
            break;
        case EDITOR_MENU_SAVE_BRUSH:
            editor_set_menu_mode(EDITOR_MENU_BRUSH);
            break;
        }
    }
    delete_task(&save->task);
}
