#pragma opt_common_subs off
#include "stages/collision.h"
#include "stages/models.h"
#include "stages/draw.h"
#include "draw/matrix.h"
#include "stages/kogane/district.h"
#include "stages/group.h"

void init_stage2_collision(Task *task)
{
    int i, cell, id;
    ScaledPlacement *p;

    for (cell = 0; cell < (long)STAGE2_CELL_COUNT; ++cell) {
        for (i = 0; i < (long)STAGE2_SPLIT_CELL_COUNT; ++i) {
            if (cell == stage2_split_cells[i]) {
                p = stage2_group2_cells[cell];
                if (p) {
                    while (placement_in_row(p)) {
                        id = p->index;
                        if (PLACEMENT_MODEL(stage2_group2_collision, id)) {
                            njPushMatrix(0);
                            translate(p->position.x, p->position.y,
                                      p->position.z);
                            njRotateXYZ(0, p->rotation.x, p->rotation.y,
                                        p->rotation.z);
                            p->flags |= PLACEMENT_COLLISION;
                            if (!p->collision) {
                                p->collision = create_collision_group(
                                    stage2_group2_collision[id]);
                            }
                            njPopMatrix(1);
                        }
                        ++p;
                    }
                }
            }
        }
    }
    njPushMatrixEx();
    for (i = 0; i < 45L; ++i) {
        if (stage2_extra_collision[i] && !stage2_extra_groups[i]) {
            stage2_extra_groups[i] =
                create_collision_group(stage2_extra_collision[i]);
        }
    }
    njPopMatrixEx();
}

void free_stage2_collision(Task *task)
{
    int cell;
    ScaledPlacement *p;
    int i;

    for (cell = 0; cell < (long)STAGE2_CELL_COUNT; ++cell) {
        p = stage2_group2_cells[cell];
        if (p) {
            while (placement_in_row(p)) {
                if ((p->flags & PLACEMENT_COLLISION) && p->collision) {
                    free_collision_group(p->collision);
                    p->collision = 0;
                }
                ++p;
            }
        }
    }
    for (i = 0; i < 45L; ++i) {
        if (stage2_extra_groups[i]) {
            free_collision_group(stage2_extra_groups[i]);
            stage2_extra_groups[i] = 0;
        }
    }
}

void register_stage2_collision(Task *task)
{
    StageGroupTask *stage = (StageGroupTask *)task;
    int i, cell;
    ScaledPlacement *p;

    register_special(stage2_special_collision, TASK_STAGE);
    for (cell = 0; cell < (long)STAGE2_CELL_COUNT; ++cell) {
        for (i = 0; i < (long)STAGE2_SPLIT_CELL_COUNT; ++i) {
            if (cell == stage2_split_cells[i]) {
                p = stage2_group2_cells[cell];
                if (p) {
                    while (placement_in_row(p)) {
                        if (p->collision) {
                            register_group(p->collision,
                                           &stage->cell_hits[cell], TASK_STAGE);
                        }
                        ++p;
                    }
                }
            }
        }
    }
    stage2_extra_hits = 0;
    for (i = 0; i < 45L; ++i) {
        if (stage2_extra_groups[i]) {
            register_group(stage2_extra_groups[i], &stage2_extra_hits,
                           TASK_STAGE);
        }
    }
}
