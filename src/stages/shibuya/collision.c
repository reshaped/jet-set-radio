#include "stages/collision.h"
#include "stages/view.h"
#include "stages/maps.h"
#pragma opt_common_subs off
#include "event/attract.h"
#include "draw/matrix.h"
#include "stages/draw.h"
#include "stages/group.h"
#include "sound/playback.h"
#include "collision/query.h"
#include "stages/shibuya/district.h"

/* return stage1_group3_collision's entry at a byte offset.
 * create_placement_collision reads the entry twice through one offset. the
 * original keeps that scaled index across the matrix calls */
static inline CollisionModel *group3_collision_at(unsigned offset)
{
    return *(CollisionModel **)((char *)stage1_group3_collision + offset);
}

static inline void create_placement_collision(Placement *p, int id,
                                              unsigned flags)
{
    unsigned offset = id * sizeof(*stage1_group3_collision);
    if (group3_collision_at(offset)) {
        njPushMatrix(0);
        translate(p->position.x, p->position.y, p->position.z);
        njRotateXYZ(0, p->rotation.x, p->rotation.y, p->rotation.z);
        p->flags |= flags;
        if (!p->collision) {
            p->collision = create_collision_group(group3_collision_at(offset));
        }
        njPopMatrix(1);
    }
}

void init_stage1_collision(Task *task)
{
    int id, i, cell, found;
    Placement *p;

    stage1_collision_sound = 0;
    for (cell = 0; cell < (long)STAGE1_CELL_COUNT; ++cell) {
        for (i = 0; i < (long)STAGE1_SPLIT_CELL_COUNT; ++i) {
            if (cell == stage1_split_cells[i]) {
                p = stage1_group3_cells[cell];
                if (p) {
                    while (p->index > -2) {
                        id = p->index;
                        if (PLACEMENT_INDEX(id, stage1_group3_collision)) {
                            create_placement_collision(p, id,
                                                       PLACEMENT_COLLISION);
                        }
                        ++p;
                    }
                }
            }
        }
    }
    for (cell = 0; cell < (long)STAGE1_CELL_COUNT; ++cell) {
        found = 0;
        for (i = 0; i < (long)STAGE1_SPLIT_CELL_COUNT; ++i) {
            if (cell == stage1_split_cells[i]) {
                found = 1;
            }
        }
        if (!found) {
            p = stage1_group3_cells[cell];
            if (p) {
                while (p->index > -2) {
                    id = p->index;
                    /* outside the split cells, only placements of models
                     * 46 to 52 collide. register_stage1_cell gathers their
                     * hits for the collision sound */
                    if (PLACEMENT_INDEX(id, stage1_group3_collision)) {
                        switch (id) {
                        case 46:
                        case 47:
                        case 48:
                        case 49:
                        case 50:
                        case 51:
                        case 52:
                            create_placement_collision(
                                p, id,
                                PLACEMENT_COLLISION | PLACEMENT_CELL_COLLISION);
                            break;
                        }
                    }
                    ++p;
                }
            }
        }
    }
    njPushMatrixEx();
    for (i = 0; i < 41L; ++i) {
        if (stage1_extra_collision[i] && !stage1_extra_groups[i]) {
            stage1_extra_groups[i] =
                create_collision_group(stage1_extra_collision[i]);
        }
    }
    njPopMatrixEx();
}

void free_stage1_collision(Task *task)
{
    int cell;
    Placement *p;
    int i;

    for (cell = 0; cell < (long)STAGE1_CELL_COUNT; ++cell) {
        p = stage1_group3_cells[cell];
        if (p) {
            while (p->index > -2) {
                if ((p->flags & PLACEMENT_COLLISION) && p->collision) {
                    free_collision_group(p->collision);
                    p->collision = 0;
                }
                ++p;
            }
        }
    }
    for (i = 0; i < 41L; ++i) {
        if (stage1_extra_groups[i]) {
            free_collision_group(stage1_extra_groups[i]);
            stage1_extra_groups[i] = 0;
        }
    }
}

void update_stage1_collision_sound(void)
{
    Task *parent = find_task(TASK_HUD_ROOT);

    if (!parent) {
        return;
    }
    if (stage1_collision_hits && !stage1_collision_sound &&
        get_stage_speed() > 1.0F && !attract_playback) {
        stage1_collision_position = *get_stage_reference();
        stage1_collision_sound =
            play_effect(0, parent, &stage1_collision_position, 17, 9, -1);
    }
    if (stage1_collision_sound && stage1_collision_sound->finished) {
        delete_task(&stage1_collision_sound->task);
        stage1_collision_sound = 0;
    }
}

void register_stage1_cell(int cell)
{
    Placement *p = stage1_group3_cells[cell];

    if (p) {
        while (p->index > -2) {
            if ((p->flags & PLACEMENT_CELL_COLLISION) && p->collision) {
                register_group(p->collision, &stage1_collision_hits,
                               TASK_STAGE);
            }
            ++p;
        }
    }
}

void register_stage1_collision(Task *task)
{
    StageGroupTask *stage = (StageGroupTask *)task;
    int i, cell;
    Placement *p;

    register_special(stage1_special_collision, TASK_STAGE);
    for (cell = 0; cell < (long)STAGE1_CELL_COUNT; ++cell) {
        for (i = 0; i < (long)STAGE1_SPLIT_CELL_COUNT; ++i) {
            if (cell == stage1_split_cells[i]) {
                p = stage1_group3_cells[cell];
                if (p) {
                    while (p->index > -2) {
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
    /* stage1_collision_hits still holds the last scan's hits, which
     * update_stage1_collision_sound reads before the groups are queued again */
    update_stage1_collision_sound();
    stage1_collision_hits = 0;
    for (cell = 0; cell < (long)STAGE1_CELL_COUNT; ++cell) {
        register_stage1_cell(cell);
    }
    stage1_extra_hits = 0;
    for (i = 0; i < 41L; ++i) {
        if (stage1_extra_groups[i]) {
            register_group(stage1_extra_groups[i], &stage1_extra_hits,
                           TASK_STAGE);
        }
    }
}
