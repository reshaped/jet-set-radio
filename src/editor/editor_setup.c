#include "draw/ninja_state.h"
#include "motion/model_pool.h"
#include "editor/editor_menu.h"
#include "editor/editor_save.h"
#include "task/factories.h"
#include "draw/texture_buffer.h"

void init_editor_menu(Task *task)
{
    EditorMenu *menu = (EditorMenu *)task;

    menu->phase = EDITOR_START_FADE;
    menu->size = 1; /* the middle size, where the size screen opens */
    menu->target = 0;
    editor_open_menu(menu);
    menu->hold[0] = 0.0F;
    menu->hold[1] = 0.0F;
    menu->hold[2] = 0.0F;
    menu->hold[3] = 0.0F;
    menu->stick_x = 0;
    menu->last_x = 0;
    menu->stick_y = 0;
    menu->last_y = 0;
    menu->draw = 0;
    menu->selection = EDITOR_BROWSE_FILES;
    njSetBackColor(0, 0, 0);
}

void editor_open_menu(EditorMenu *menu)
{
    menu->mode = EDITOR_MENU_START;
}

void editor_open_files(EditorMenu *menu)
{
    menu->mode = EDITOR_MENU_FILES;
}

void editor_open_sizes(EditorMenu *menu)
{
    menu->size_choice = menu->size;
    menu->mode = EDITOR_MENU_SIZE;
}

/* loop unrolling is off for editor_start_canvas */
#pragma opt_unroll_loops off
void editor_start_canvas(EditorMenu *menu)
{
    CanvasSet set = editor_canvases;
    Task *letters = find_task(TASK_EDITOR_CANVAS);
    Task *brush = find_task(TASK_EDITOR_BRUSH);
    unsigned i;

    for (i = 0; i < CANVAS_COUNT; i++) {
        set.slots[i].width = graffiti_width[menu->size];
        set.slots[i].height = graffiti_height[menu->size];
    }
    release_texture_buffers(menu->target);
    menu->target = create_texture_buffers(set.slots, CANVAS_COUNT);
    menu->x_start = 0;
    if (!brush) {
        create_brush(&menu->task);
    }
    if (!letters) {
        create_editor(&menu->task);
    }

    menu->mode = EDITOR_MENU_LETTERS;
    reset_model_pool();
}
