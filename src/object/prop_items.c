#include "timing.h"
#include "object/prop_items.h"
#include "motion/angles.h"

/* where texture_byte points in the model's polygon data: the byte each draw
 * sets to the item's texture */
#define TEXTURE_BYTE_OFFSET 10

Task *create_prop_items(Task *parent, float x, float y, float z)
{
    PropItems *group = 0;
    int id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);

    if (id >= 0) {
        group = (PropItems *)create_task_with_arg(
            parent, update_prop_items, 0, init_prop_items, destroy_prop_items,
            sizeof(PropItems), id, group, 0);
        if (group) {
            group->position.x = x;
            group->position.y = y;
            group->position.z = z;
            group->ticks = 0;
        }
    }
    return (Task *)group;
}

void init_prop_items(Task *task, void *arg)
{
    GROUP(task)->state = PROP_GROUP_START;
}

void destroy_prop_items(Task *task)
{
    release_task_id(task->id);
}

void update_prop_items(Task *task)
{
    Task *child;
    switch (GROUP(task)->state) {
    case PROP_GROUP_START:
        create_prop_item(task, GROUP(task)->position.x, GROUP(task)->position.y,
                         GROUP(task)->position.z);
        GROUP(task)->state = PROP_GROUP_ACTIVE;
        /* fall through */
    case PROP_GROUP_ACTIVE:
        ++GROUP(task)->ticks;
        if (GROUP(task)->ticks > 4 * GAME_TICKS_PER_SECOND) {
            for (child = task->child; child; child = child->next) {
                stop_prop_item(child);
            }
            GROUP(task)->state = PROP_GROUP_WAIT_CHILDREN;
        }
        break;
    case PROP_GROUP_WAIT_CHILDREN:
        if (!task->child) {
            GROUP(task)->state = PROP_GROUP_REMOVE;
        }
        break;
    case PROP_GROUP_REMOVE:
        delete_task(task);
        break;
    }
}

Task *create_prop_item(Task *group, float x, float y, float z)
{
    PropItem *item = 0;
    int id = reserve_task_id(TASK_PROP_ITEM_FIRST, TASK_PROP_ITEM_LAST);

    if (id >= 0) {
        item = (PropItem *)create_task_with_arg(
            group, update_prop_item, draw_prop_item, init_prop_item,
            destroy_prop_item, sizeof(PropItem), id, item, 0);
        if (item) {
            item->position.x = x;
            item->position.y = y;
            item->position.z = z;
            item->model = stage_object_model_d;
            item->textures = stage_object_texture_d;
            item->sphere = create_sphere(group->id);
            item->body = create_body(16, 16, 0, &prop_item_model);
            item->yaw = 0;
            /* @bug roll is in degrees, but it starts at ANGLE_QUARTER_TURN,
             * a quarter turn only in 1/65536 turns. read as degrees, it is
             * 16384 */
            item->roll = ANGLE_QUARTER_TURN;
            item->ticks = 0;
            item->unused_flag = 1;
            item->sound = 0;
            item->texture_byte = item->model->mesh->polygons;
            item->texture_byte += TEXTURE_BYTE_OFFSET;
            item->group = group;
            item->owner = group->parent;
            item->owner_id = item->owner->id;
        }
    }
    return (Task *)item;
}

void stop_prop_item(Task *task)
{
    ITEM(task)->state = PROP_ITEM_STOP;
}

void init_prop_item(Task *task, void *arg)
{
    ITEM(task)->state = PROP_ITEM_START;
}

void destroy_prop_item(Task *task)
{
    free_sphere(ITEM(task)->sphere);
    free_body(ITEM(task)->body);
    release_task_id(task->id);
}
