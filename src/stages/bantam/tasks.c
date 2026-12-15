#include "stages/motion_prop.h"
#include "object/area.h"
#include "stages/place56.h"

/* nothing reads this. init_stage5_object_state and clear_stage5_object_state
 * only zero it */
int stage5_object_state;

/* common subexpression elimination is off for spawn_stage5_group4 alone.
 * each walk computes the address of the cell's row where it is written */
#pragma opt_common_subs off
/* the cell's area volumes come first: each STAGE_LINKED placement inside one
 * takes the volume's task in data.linked */
void spawn_stage5_group4(Task *task, int cell)
{
    TaskPlacement *p;
    Task *parent = find_task(TASK_STAGE_EFFECTS);
    TaskPlacement *q;
    int id, offset;

    if (parent) {
        /* the two outer walks reach the cell's row by its byte offset. the
         * linking walk indexes it by cell, as the original's loads do */
        offset = cell * sizeof(*stage5_group4_cells);
        stage_object_models = stage5_group3_models;
        stage_object_lod_models = stage5_group3_lod_models;
        stage_object_textures = stage5_group3_textures;
        stage_object_lod_textures = stage5_group3_lod_textures;
        stage_object_collision = stage5_group3_collision;
        p = *(TaskPlacement **)((char *)stage5_group4_cells + offset);
        if (p) {
            while (placement_in_row(p)) {
                id = p->index;
                if (PLACEMENT_INDEX(id, stage5_object_types) && !p->task &&
                    stage5_object_types[id] == STAGE_PARENT) {
                    p->task = create_scaled_area(parent, p);
                    if (p->task) {
                        q = stage5_group4_cells[cell];
                        while (placement_in_row(q)) {
                            id = q->index;
                            if (PLACEMENT_INDEX(id, stage5_object_types) &&
                                stage5_object_types[id] == STAGE_LINKED &&
                                scaled_area_contains_point(p, q)) {
                                q->data.linked = p->task;
                                q->flags |= PLACEMENT_LINKED;
                            }
                            ++q;
                        }
                    }
                }
                ++p;
            }
            p = *(TaskPlacement **)((char *)stage5_group4_cells + offset);
            while (placement_in_row(p)) {
                id = p->index;
                if (!PLACEMENT_INDEX(id, stage5_object_types)) {
                    ++p;
                    continue;
                }
                if (stage5_object_types[id] == STAGE_PARENT) {
                    ++p;
                    continue;
                }
                if (!p->task) {
                    switch (id) {
                    case BANTAM_GATE:
                        p->task = create_stage5_gate(parent, p);
                        break;
                    case BANTAM_BARRIER:
                        p->task = create_stage5_barrier(parent, p);
                        break;
                    case BANTAM_SWING_A:
                    case BANTAM_SWING_B:
                        p->task = create_stage5_swing(parent, p);
                        break;
                    default:
                        /* create_scaled_bounce takes a bare effect ID, which
                         * its update plays from bank 16. stage5_object_sound
                         * packs bank 16 for every model ID that reaches here,
                         * so masking off the bank loses nothing */
                        p->task = create_scaled_bounce(
                            parent, p, stage5_object_sound(id) & 0xffff);
                        break;
                    }
                }
                ++p;
            }
        }
    }
}

#pragma opt_common_subs on
void delete_stage5_group4(Task *task, int cell)
{
    TaskPlacement *p;

    if (find_task(TASK_STAGE_EFFECTS)) {
        p = stage5_group4_cells[cell];
        if (p) {
            while (placement_in_row(p)) {
                if (p->task) {
                    delete_task(p->task);
                    p->task = 0;
                }
                ++p;
            }
        }
    }
}

void clear_stage5_group4(Task *task, int cell)
{
    TaskPlacement *p;

    if (find_task(TASK_STAGE_EFFECTS)) {
        p = stage5_group4_cells[cell];
        if (p) {
            while (placement_in_row(p)) {
                if (p->task) {
                    p->task = 0;
                }
                ++p;
            }
        }
    }
}

void init_stage5_object_state(void)
{
    stage5_object_state = 0;
}

void clear_stage5_object_state(void)
{
    stage5_object_state = 0;
}

unsigned stage5_object_sound(int index)
{
    switch (index) {
    case BANTAM_BARRIER:
        return 0x10001e;
    case BANTAM_SWING_A:
    case BANTAM_SWING_B:
        return 0x110007;
    case BANTAM_GATE:
        return 0x100027;
    case 3:
        return 0x10001f;
    case 14:
        return 0x100022;
    case 17:
        return 0x100020;
    case 9:
    case 10:
    case 11:
        return 0x10001b;
    case 0:
        return 0x10001c;
    case 4:
        return 0x100020;
    case 15:
        return 0x10001c;
    case 2:
        return 0x10001f;
    default:
        return 0x10001b;
    }
}

SoundEffect *play_stage5_effect(Task *parent, unsigned sound, Vec3 *position)
{
    unsigned bank = (sound & 0xffff0000) >> 16;
    unsigned id = sound & 0xffff;
    return play_effect(0, parent, position, bank, id, -1);
}

void position_stage5_effect(SoundEffect *effect, Vec3 *position)
{
    position_effect(effect, position);
}
