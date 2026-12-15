#include <assert.h>
#include "object/area.h"
#include "stages/place56.h"
#include "stages/grind_square/scroll.h"

TaskPlacement *stage5_group4_cells[STAGE5_CELL_COUNT];
TaskPlacement *stage6_group3_cells[STAGE6_CELL_COUNT];
Model **stage_object_models, **stage_object_lod_models;
TextureList **stage_object_textures, **stage_object_lod_textures;
CollisionModel **stage_object_collision;
Model *stage5_group3_models[20], *stage5_group3_lod_models[20];
TextureList *stage5_group3_textures[20], *stage5_group3_lod_textures[20];
CollisionModel *stage5_group3_collision[20];

UvAnimation stage6_scroll_0, stage6_scroll_1, stage6_scroll_2, stage6_scroll_3;
UvAnimation stage6_scroll_4, stage6_scroll_5, stage6_scroll_6, stage6_scroll_7;
UvAnimation stage6_scroll_8, stage6_scroll_9, stage6_scroll_12,
    stage6_scroll_13;
UvAnimation stage6_scroll_17, stage6_scroll_19, stage6_scroll_25;
UvAnimation stage6_scroll_32, stage6_scroll_34;

static Task effects, area, child, gate;

Task *find_task(int id)
{
    assert(id == TASK_STAGE_EFFECTS);
    return &effects;
}

Task *create_scaled_area(Task *parent, TaskPlacement *p)
{
    assert(parent == &effects && p->index == BANTAM_AREA);
    return &area;
}

int scaled_area_contains_point(TaskPlacement *p, TaskPlacement *point)
{
    assert(p->task == &area && point->index == 0);
    return 1;
}

Task *create_scaled_bounce(Task *parent, TaskPlacement *p, int sound)
{
    assert(parent == &effects && p->index == 0);
    assert(p->data.linked == &area && (p->flags & PLACEMENT_LINKED));
    return &child;
}

Task *create_stage5_gate(Task *parent, TaskPlacement *p)
{
    assert(parent == &effects && p->index == BANTAM_GATE);
    assert(p->data.motion == STAGE_MOTION(0x1545e8));
    return &gate;
}

Task *create_stage5_swing(Task *parent, TaskPlacement *p)
{
    assert(0);
    return 0;
}

Task *create_stage5_barrier(Task *parent, TaskPlacement *p)
{
    assert(0);
    return 0;
}

int main(void)
{
    /* index -1 leaves a slot empty, and -2 ends a row. the port skips index
     * 20, past stage5_object_types. index 0 has no case of its own, so it
     * becomes STAGE_LINKED, a child of the area's volume */
    TaskPlacement row[] = {{.index = BANTAM_AREA}, {.index = -1},
                           {.index = 20},          {.index = 0},
                           {.index = BANTAM_GATE}, {.index = -2}};
    TaskPlacement scroll[] = {{.index = GRIND_SQUARE_SIMPLE_UV},
                              {.index = GRIND_SQUARE_UV_WITH_MOTION_FLAG},
                              {.index = GRIND_SQUARE_PLATFORM},
                              {.index = -2}};
    stage5_group4_cells[0] = row;
    init_stage5_objects(0);
    assert(stage5_object_types[BANTAM_AREA] == STAGE_PARENT);
    assert(stage5_object_types[0] == STAGE_LINKED);
    assert(stage5_object_types[BANTAM_GATE] == STAGE_SPECIAL);
    spawn_stage5_group4(0, 0);
    assert(row[0].task == &area && row[3].task == &child &&
           row[4].task == &gate);
    assert(!row[1].task && !row[1].flags && !row[2].task && !row[2].flags);
    clear_stage5_group4(0, 0);
    assert(!row[0].task && !row[3].task && !row[4].task);

    stage6_group3_cells[STAGE6_CELL_COUNT - 1] = scroll;
    init_stage6_objects(0);
    assert(scroll[0].data.scroll == &stage6_scroll_19 &&
           scroll[0].flags == PLACEMENT_UV);
    assert(scroll[1].data.scroll == &stage6_scroll_25 &&
           scroll[1].flags == PLACEMENT_MOTION);
    assert(scroll[2].data.motion == STAGE_MOTION(0x17e208) &&
           scroll[2].flags == PLACEMENT_MOTION);
    return 0;
}
