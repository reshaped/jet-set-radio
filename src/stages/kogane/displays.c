#include "draw/ninja_state.h"
#include "stages/kogane/displays.h"
#include "stages/stage_parents.h"
#include "timing.h"
#include "stages/group.h"
#include "draw/matrix.h"
#include "stages/draw.h"
#include "motion/mesh.h"

/* the offset of the texture ID's low byte in a display model's polygon
 * list. each draw writes the frame there, so the frame picks the texture */
#define TEXTURE_ID_OFFSET 14

/* the frame steps through textures 0 to LAST_TEXTURE, then wraps to 0 */
#define LAST_TEXTURE 15

typedef struct {
    Task task;
    int reserved;
    Model *model, *overlay;
    TextureList *textures, *overlay_textures;
    /* nothing sets overlay_id */
    unsigned char *texture_id, *overlay_id;
    float frame;
} Display;

typedef struct {
    Command command;
    Model *model, *overlay;
    TextureList *textures, *overlay_textures;
    unsigned char *texture_id, *overlay_id;
    unsigned frame;
} DisplayCommand;

/* nothing sets the overlays, so no display draws one */
TextureList *stage2_overlay_textures_b;
Model *stage2_overlay_b;
TextureList *stage2_overlay_textures_a;
Model *stage2_overlay_a;

void remove_display(Task *stage, int area);
void init_display(Display *display, int area);
void destroy_display(Display *display);
void update_display(Display *display);
void draw_display(Display *display);
void prepare_display(Display *display);
void init_display_command(Display *display, DisplayCommand *cmd);
void destroy_display_command(DisplayCommand *cmd);
void draw_display_command(DisplayCommand *cmd);

static inline void remove_displays(Task *stage)
{
    remove_display(stage, 0);
    remove_display(stage, 1);
    remove_display(stage, 3);
}

void change_stage2_display_cell(Task *stage, int cell, int old)
{
    (void)old;
    switch (cell) {
    case 98:
        remove_displays(stage);
        break;
    case 101:
        remove_displays(stage);
        break;
    case 104:
        remove_displays(stage);
        break;
    case 106:
        remove_displays(stage);
        break;
    case 108:
        remove_displays(stage);
        break;
    case 36:
        spawn_stage2_display(stage, 0);
        break;
    case 37:
        spawn_stage2_display(stage, 0);
        break;
    case 63:
        spawn_stage2_display(stage, 0);
        break;
    case 81:
        spawn_stage2_display(stage, 0);
        break;
    }
    switch (cell) {
    case 99:
        remove_displays(stage);
        break;
    case 103:
        remove_displays(stage);
        break;
    case 105:
        remove_displays(stage);
        break;
    case 106:
        remove_displays(stage);
        break;
    case 109:
        remove_displays(stage);
        break;
    case 100:
        spawn_stage2_display(stage, 1);
        break;
    case 107:
        spawn_stage2_display(stage, 1);
        break;
    case 50:
        spawn_stage2_display(stage, 1);
        break;
    case 58:
        spawn_stage2_display(stage, 1);
        break;
    case 110:
        spawn_stage2_display(stage, 1);
        break;
    }
}

void init_stage2_displays(Task *stage)
{
    (void)stage;
}

void delete_stage2_displays(Task *stage)
{
    unsigned area;
    for (area = 0; area < CAMERA_AREA_MAX; area++) {
        remove_display(stage, area);
    }
}

void clear_stage2_displays(Task *stage)
{
    Task **slots = ((StageGroupTask *)stage)->buffer;
    int i;
    for (i = 0; i < CAMERA_AREA_MAX; i++) {
        slots[i] = 0;
    }
}

void spawn_stage2_display(Task *stage, int area)
{
    Task *parent;
    Task **slots = ((StageGroupTask *)stage)->buffer;
    int id;

    parent = find_task(TASK_STAGE_DISPLAYS);
    if (!parent) {
        return;
    }
    if (area == 0 || area == 1 || area == 3) {
        if (!slots[area]) {
            id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
            if (id >= 0) {
                slots[area] = create_task_with_arg(
                    parent, (TaskCallback)update_display,
                    (TaskCallback)draw_display, (TaskInit)init_display,
                    (TaskCallback)destroy_display, sizeof(Display), id,
                    (void *)area, TASK_WHEN_BUSY);
            }
        }
    }
}

void remove_display(Task *stage, int area)
{
    Task **slots = ((StageGroupTask *)stage)->buffer;
#ifdef NONMATCHING
    if (area < 0 || area >= CAMERA_AREA_MAX) {
        return;
    }
#endif
    if (find_task(TASK_STAGE_DISPLAYS)) {
        if (slots[area]) {
            delete_task(slots[area]);
            slots[area] = 0;
        }
    } else {
        slots[area] = 0;
    }
}

void init_display(Display *display, int area)
{
    if (area == 0 || area == 3) {
        display->model = stage2_object_model_a;
        display->overlay = stage2_overlay_a;
        display->textures = stage2_object_texture_a;
        display->overlay_textures = stage2_overlay_textures_a;
        if (display->model) {
            display->texture_id = display->model->mesh->polygons;
            display->texture_id += TEXTURE_ID_OFFSET;
        }
    } else if (area == 1) {
        display->model = stage2_object_model_b;
        display->overlay = stage2_overlay_b;
        display->textures = stage2_object_texture_b;
        display->overlay_textures = stage2_overlay_textures_b;
        if (display->model) {
            display->texture_id = display->model->mesh->polygons;
            display->texture_id += TEXTURE_ID_OFFSET;
        }
    }
    prepare_display(display);
}

void destroy_display(Display *display)
{
    release_task_id(display->task.id);
}

void update_display(Display *display)
{
    display->frame += MOTION_STEP;
    if (display->frame > LAST_TEXTURE) {
        display->frame = 0;
    }
    prepare_display(display);
}

void draw_display(Display *display)
{
    apply_cell_lighting();
    njControl3D(NJD_CONTROL_3D_SHADOW);
    if (display->overlay) {
        njSetTexture(display->overlay_textures);
        njCnkEasyDrawObject(display->overlay);
    }
    if (display->model) {
        *display->texture_id = (int)display->frame;
        njSetTexture(display->textures);
        njCnkEasyDrawObject(display->model);
    }
}

void prepare_display(Display *display)
{
    njPushMatrix(0);
    display->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(display->task.matrix));
    njPopMatrix(1);
    create_command(&display->task, (CommandCallback)draw_display_command,
                   (CommandInit)init_display_command,
                   (CommandCallback)destroy_display_command,
                   sizeof(DisplayCommand));
}

void init_display_command(Display *display, DisplayCommand *cmd)
{
    cmd->model = display->model;
    cmd->overlay = display->overlay;
    cmd->textures = display->textures;
    cmd->overlay_textures = display->overlay_textures;
    cmd->texture_id = display->texture_id;
    cmd->overlay_id = display->overlay_id;
    cmd->frame = display->frame;
}

void destroy_display_command(DisplayCommand *cmd)
{
    (void)cmd;
}

void draw_display_command(DisplayCommand *cmd)
{
    apply_cell_lighting();
    njControl3D(NJD_CONTROL_3D_SHADOW);
    if (cmd->overlay) {
        njSetTexture(cmd->overlay_textures);
        njCnkEasyDrawObject(cmd->overlay);
    }
    if (cmd->model) {
        *cmd->texture_id = cmd->frame;
        njSetTexture(cmd->textures);
        njCnkEasyDrawObject(cmd->model);
    }
}
