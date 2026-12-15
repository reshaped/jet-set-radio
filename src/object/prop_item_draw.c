#include "stages/view.h"
#include "runtime.h"
#include "object/prop_items.h"
#include "draw/matrix.h"

#define DRAW_OFFSET_Y (-2.0F)

/* items share stage object model d. each draw, live or queued, first sets
 * the byte texture_byte points at in the model. the byte cycles through
 * textures 0 to TEXTURE_MASK, one a tick */
#define TEXTURE_MASK 7

void draw_prop_item(Task *task)
{
    *ITEM(task)->texture_byte = ITEM(task)->ticks & TEXTURE_MASK;
    if (!stage_in_range(ITEM(task)->position.x, ITEM(task)->position.z)) {
        return;
    }
    if (!in_view_a(&ITEM(task)->position)) {
        return;
    }
    if (ITEM(task)->model) {
        apply_cell_lighting();
        njControl3D(0);
        njSetTexture(ITEM(task)->textures);
        njUnitRotPortion(0);
        njScale(0, 1.0F, -1.0F, 1.0F);
        njCnkEasyDrawObject(ITEM(task)->model);
    }
}

void prepare_prop_item(Task *task)
{
    float distance = stage_reference_distance_sq(&ITEM(task)->position);
    njPushMatrix(0);
    njTranslate(0, ITEM(task)->position.x,
                ITEM(task)->position.y + DRAW_OFFSET_Y, ITEM(task)->position.z);
    if (rand() / RAND_RANGE > 0.5F) {
        njScale(0, -1.0F, 1.0F, 1.0F);
    }
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
    njPopMatrix(1);
    if (distance < PROP_DRAW_DISTANCE_SQ) {
        create_command(task, draw_prop_item_command, init_prop_item_command,
                       destroy_prop_item_command, sizeof(PropItemCommand));
    }
}

void init_prop_item_command(Task *task, Command *entry)
{
    PropItem *item = (PropItem *)task;
    PropItemCommand *cmd = (PropItemCommand *)entry;
    cmd->textures = item->textures;
    cmd->model = item->model;
    cmd->ticks = item->ticks;
    cmd->texture_byte = item->texture_byte;
}

void destroy_prop_item_command(Command *entry)
{
}

void draw_prop_item_command(Command *entry)
{
    PropItemCommand *cmd = (PropItemCommand *)entry;
    *cmd->texture_byte = cmd->ticks & TEXTURE_MASK;
    njControl3D(0);
    if (cmd->model) {
        njSetTexture(cmd->textures);
        njUnitRotPortion(0);
        njScale(0, 1.0F, -1.0F, 1.0F);
        njCnkEasyDrawObject(cmd->model);
    }
}
