#include "draw/matrix.h"
#include "stages/draw56.h"
#include "stages/bantam/overrides.h"

void restore_stage5_cells(void);
void create_stage5_override_groups(void);
void free_stage5_override_groups(void);

static inline void clear_override_flags(void)
{
    stage5_cell_overrides[0].active = 0;
    stage5_cell_overrides[1].active = 0;
    stage5_cell_overrides[2].active = 0;
    stage5_cell_overrides[3].active = 0;
}

void init_stage5_overrides(Task *task)
{
    clear_override_flags();
}

void remove_stage5_overrides(Task *task)
{
    free_stage5_override_groups();
    restore_stage5_cells();
    clear_override_flags();
}

void apply_stage5_overrides(int mask)
{
    int i;

    for (i = 0; i < STAGE5_OVERRIDE_COUNT; ++i) {
        if (mask & (1 << i)) {
            stage5_group2_cells[stage5_cell_overrides[i].cell] =
                stage5_cell_overrides[i].replacement;
            stage5_cell_overrides[i].active = 1;
        }
    }
    create_stage5_override_groups();
}

void restore_stage5_cells(void)
{
    int i;

    for (i = 0; i < STAGE5_OVERRIDE_COUNT; ++i) {
        if (stage5_cell_overrides[i].active) {
            stage5_group2_cells[stage5_cell_overrides[i].cell] =
                stage5_cell_overrides[i].original;
            stage5_cell_overrides[i].active = 0;
        }
    }
}

void create_stage5_override_groups(void)
{
    int i, id;
    TaskPlacement *p;

    for (i = 0; i < STAGE5_OVERRIDE_COUNT; ++i) {
        if (stage5_cell_overrides[i].active) {
            p = stage5_group2_cells[stage5_cell_overrides[i].cell];
            if (p) {
                while (placement_in_row(p)) {
                    id = p->index;
                    if (PLACEMENT_MODEL(stage5_group2_collision, id)) {
                        njPushMatrix(0);
                        translate(p->position.x, p->position.y, p->position.z);
                        rotate_x(p->rotation.x);
                        rotate_y(p->rotation.y);
                        rotate_z(p->rotation.z);
                        p->flags |= PLACEMENT_COLLISION;
                        p->data.collision =
                            create_collision_group(stage5_group2_collision[id]);
                        njPopMatrix(1);
                    }
                    ++p;
                }
            }
        }
    }
}

void free_stage5_override_groups(void)
{
    int i;
    TaskPlacement *p;

    for (i = 0; i < STAGE5_OVERRIDE_COUNT; ++i) {
        if (stage5_cell_overrides[i].active) {
            p = stage5_group2_cells[stage5_cell_overrides[i].cell];
            if (p) {
                while (placement_in_row(p)) {
                    if ((p->flags & PLACEMENT_COLLISION) && p->data.collision) {
                        free_collision_group(p->data.collision);
                        p->data.collision = 0;
                    }
                    ++p;
                }
            }
        }
    }
}

void register_stage5_overrides(Task *task)
{
    int i, cell;
    TaskPlacement *p;

    for (i = 0; i < STAGE5_OVERRIDE_COUNT; ++i) {
        if (stage5_cell_overrides[i].active) {
            cell = stage5_cell_overrides[i].cell;
            p = stage5_group2_cells[cell];
            if (p) {
                while (placement_in_row(p)) {
                    if ((p->flags & PLACEMENT_COLLISION) && p->data.collision) {
                        register_group(
                            p->data.collision,
                            &((StageGroupTask *)task)->cell_hits[cell],
                            TASK_STAGE);
                    }
                    ++p;
                }
            }
        }
    }
}
