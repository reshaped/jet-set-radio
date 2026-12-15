#include "stages/stage_parents.h"
#include "stages/benten/district.h"
#include "stages/benten/props.h"
#include "stages/benten/script_prop.h"
#include "stages/benten/breakable.h"
#include "stages/placements.h"
#include "sound/ambient_sound.h"

/* nothing reads a breakable's flags 0x02 and 0x08 */
#define UNREAD_BREAKABLE_FLAGS 0x0a

/* spawn_persistent_stage3_props steps a byte offset beside the cell, as the
 * original's loop does. copy propagation and strength reduction are off for
 * it alone */
#pragma opt_propagation off
#pragma opt_strength_reduction off
void spawn_persistent_stage3_props(Task *stage)
{
    Stage3Placement **list;
    int cell;
    Task *parent;
    int offset;
    Stage3Placement *p;

    parent = find_task(TASK_STAGE_EFFECTS);
    if (parent) {
        cell = 0;
        if (cell < STAGE3_CELL_COUNT) {
            offset = 0;
            do {
                list = *(Stage3Placement ***)((char *)stage3_group3_cells +
                                              offset);
                if (list) {
                    while ((p = *list)) {
                        if (p->index < 0) {
                            ++list;
                            continue;
                        }
                        if (!p->task) {
                            switch (p->index) {
                            case BENTEN_CONTACT_A:
                            case BENTEN_CONTACT_B:
                                p->task = create_contact_prop(parent, p);
                                break;
                            case BENTEN_SCRIPTED:
                                p->task = create_stage3_script_prop(parent, p);
                                break;
                            }
                        }
                        ++list;
                    }
                }
                ++cell;
                offset += sizeof(*stage3_group3_cells);
            } while (cell < STAGE3_CELL_COUNT);
        }
    }
}

#pragma opt_strength_reduction reset
#pragma opt_propagation reset

void delete_stage3_group3(Task *stage, int cell)
{
    Stage3Placement **list, *p;

    if (find_task(TASK_STAGE_EFFECTS)) {
        list = stage3_group3_cells[cell];
        if (list) {
            while ((p = *list)) {
                if (p->index != BENTEN_SCRIPTED &&
                    p->index != BENTEN_CONTACT_A &&
                    p->index != BENTEN_CONTACT_B && p->task) {
                    delete_task(p->task);
                    p->task = 0;
                }
                ++list;
            }
        }
    }
}

void clear_stage3_group3(Task *stage, int cell)
{
    Stage3Placement **list = stage3_group3_cells[cell];
    Stage3Placement *p;

    if (list) {
        while ((p = *list)) {
            if (p->index != BENTEN_SCRIPTED && p->index != BENTEN_CONTACT_A &&
                p->index != BENTEN_CONTACT_B && p->task) {
                p->task = 0;
            }
            ++list;
        }
    }
}

void spawn_stage3_group5(Task *task, int cell)
{
    Stage3Placement **list;
    int index;
    Task *parent;
    Stage3Placement *p;
    int id;

    parent = find_task(TASK_STAGE_EFFECTS);
    if (parent) {
        list = stage3_group5_cells[cell];
        if (list) {
            while ((p = *list)) {
                index = p->index;
                if (index < 0) {
                    ++list;
                    continue;
                }
                if (!p->task) {
                    switch (index) {
                    case BENTEN_BREAKABLE:
                        p->task = create_stage3_breakable(
                            parent, p,
                            PROP_GROUP5 | PROP_LOOP | UNREAD_BREAKABLE_FLAGS);
                        break;
                    case BENTEN_UV_A:
                    case BENTEN_UV_B:
                    case BENTEN_UV_C:
                        p->task = create_stage3_uv_prop(parent, p);
                        break;
                    default:
                        id = reserve_task_id(TASK_SHARED_FIRST,
                                             TASK_SHARED_LAST);
                        if (id >= 0) {
                            p->task = create_task_with_arg(
                                parent, (TaskCallback)update_stage3_knock_prop,
                                (TaskCallback)draw_stage3_knock_prop,
                                (TaskInit)init_stage3_knock_prop,
                                (TaskCallback)destroy_stage3_knock_prop,
                                sizeof(Stage3KnockProp), id, p, 0);
                            task = p->task;
                            if (task) {
                                ((Stage3KnockProp *)task)->sound_id =
                                    object_sound(index);
                            }
                        }
                        break;
                    }
                }
                ++list;
            }
        }
    }
}

void delete_stage3_group5(Task *stage, int cell)
{
    Stage3Placement **list, *p;

    if (find_task(TASK_STAGE_EFFECTS)) {
        list = stage3_group5_cells[cell];
        if (list) {
            while ((p = *list)) {
                if (p->task) {
                    delete_task(p->task);
                    p->task = 0;
                }
                ++list;
            }
        }
    }
}

void clear_stage3_group5(Task *stage, int cell)
{
    Stage3Placement **list = stage3_group5_cells[cell];
    Stage3Placement *p;

    if (list) {
        while ((p = *list)) {
            if (p->task) {
                p->task = 0;
            }
            ++list;
        }
    }
}
