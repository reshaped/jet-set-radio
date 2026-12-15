#include "draw/matrix.h"
#include "stages/benten/overrides.h"
#include "stages/stage_time.h"
#include "stages/benten/district.h"
#include "stages/draw56.h"

/* the final stage's timeout callback, which the program places among
 * Benten's functions */
void stagelast_timeout(void)
{
}

void init_stage3_overrides(Task *task)
{
    int i;
    for (i = 0; i < STAGE3_OVERRIDE_COUNT; i++) {
        stage3_cell_overrides[i].active = 0;
    }
}

void remove_stage3_overrides(Task *task)
{
    int i;
    free_stage3_override_groups();
    restore_stage3_cells();
    for (i = 0; i < STAGE3_OVERRIDE_COUNT; i++) {
        stage3_cell_overrides[i].active = 0;
    }
}

/* loop unrolling is off from here to the file's end. each loop over the
 * STAGE3_OVERRIDE_COUNT overrides stays a loop */
#pragma opt_unroll_loops off

void apply_stage3_overrides(int mask)
{
    int i;
    for (i = 0; i < STAGE3_OVERRIDE_COUNT; i++) {
        if (mask & (1 << i)) {
            stage3_group2_cells[stage3_cell_overrides[i].cell] =
                stage3_cell_overrides[i].replacement;
            stage3_cell_overrides[i].active = 1;
        }
    }
    create_stage3_override_groups();
}

void restore_stage3_cells(void)
{
    int i;
    for (i = 0; i < STAGE3_OVERRIDE_COUNT; i++) {
        if (stage3_cell_overrides[i].active) {
            stage3_group2_cells[stage3_cell_overrides[i].cell] =
                stage3_cell_overrides[i].original;
            stage3_cell_overrides[i].active = 0;
        }
    }
}

void create_stage3_override_groups(void)
{
    int i, index;
    for (i = 0; i < STAGE3_OVERRIDE_COUNT; i++) {
        if (stage3_cell_overrides[i].active) {
            Stage3Placement *p =
                stage3_group2_cells[stage3_cell_overrides[i].cell];
            if (p) {
                for (; placement_in_row(p); p++) {
                    index = p->index;
                    if (PLACEMENT_MODEL(stage3_group2_collision, index)) {
                        njPushMatrix(0);
                        translate(p->position.x, p->position.y, p->position.z);
                        rotate_x(p->rotation.x);
                        rotate_y(p->rotation.y);
                        rotate_z(p->rotation.z);
                        p->flags |= PLACEMENT_COLLISION;
                        p->data.collision = create_collision_group(
                            stage3_group2_collision[index]);
                        njPopMatrix(1);
                    }
                }
            }
        }
    }
}

void free_stage3_override_groups(void)
{
    int i;
    for (i = 0; i < STAGE3_OVERRIDE_COUNT; i++) {
        if (stage3_cell_overrides[i].active) {
            Stage3Placement *p =
                stage3_group2_cells[stage3_cell_overrides[i].cell];
            if (p) {
                for (; placement_in_row(p); p++) {
                    if ((p->flags & PLACEMENT_COLLISION) && p->data.collision) {
                        free_collision_group(p->data.collision);
                        p->data.collision = 0;
                    }
                }
            }
        }
    }
}

void register_stage3_overrides(Task *task)
{
    int i;
    for (i = 0; i < STAGE3_OVERRIDE_COUNT; i++) {
        if (stage3_cell_overrides[i].active) {
            int cell = stage3_cell_overrides[i].cell;
            Stage3Placement *p = stage3_group2_cells[cell];
            if (p) {
                for (; placement_in_row(p); p++) {
                    if ((p->flags & PLACEMENT_COLLISION) && p->data.collision) {
                        register_group(
                            p->data.collision,
                            &((StageGroupTask *)task)->cell_hits[cell],
                            TASK_STAGE);
                    }
                }
            }
        }
    }
}
