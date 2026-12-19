#include "stages/place56.h"
#include "stages/draw56.h"
#if defined(DREAMCAST) && SHINE_SCENERY
#include "shine_stage.h"
#endif

void draw_stage6_cell(int cell);
void draw_stage6_group0(int cell);
void draw_stage6_group1(int cell);
void draw_stage6_group2(int cell);

void clear_stage6_objects(Task *task)
{
    int cell;

    for (cell = 0; cell < STAGE6_CELL_COUNT; ++cell) {
        clear_stage6_group3(task, cell);
        clear_stage6_group5(task, cell);
    }
}

void draw_all_stage6_cells(Task *task)
{
    int cell;
    BEGIN_CELL_DRAW();
#if defined(DREAMCAST) && SHINE_SCENERY
    if (shine_stage_draw(6, 0, 0)) {
        END_CELL_DRAW();
        return;
    }
#endif
    for (cell = 0; cell < STAGE6_CELL_COUNT; ++cell) {
        draw_stage6_cell(cell);
    }
    END_CELL_DRAW();
}

#pragma opt_common_subs off
void draw_stage6_cells(Task *task)
{
    int cell = get_stage_cell();
    int *visible;

    if (cell >= 0) {
        BEGIN_CELL_DRAW();
#if defined(DREAMCAST) && SHINE_SCENERY
        if (shine_stage_draw(6, &cell, 1)) {
            END_CELL_DRAW();
            return;
        }
#endif
        draw_stage6_cell(cell);
        visible = stage_visibility[cell].visible;
        while (*visible >= 0) {
            draw_stage6_cell(*visible);
            ++visible;
        }
        END_CELL_DRAW();
    }
}
#pragma opt_common_subs on

void draw_stage6_cell(int cell)
{
    njControl3D(NJD_CONTROL_3D_SHADOW);
    draw_stage6_group0(cell);
    draw_stage6_group1(cell);
    draw_stage6_group2(cell);
}

void draw_stage6_group0(int cell)
{
    Placement *p = stage6_group0_cells[cell];
    Model *model;
    TextureList *textures;
    int id;

    if (p) {
        BEGIN_CELL_ROW(GRIND_SQUARE_GROUP0, cell, p, stage6_draw_distance_0);
        while (placement_in_row(p)) {
            SKIP_CULLED_RUN(p);
            id = p->index;
            if (id < 0) {
                ++p;
                continue;
            }
            if (cell != 0) {
                switch (id) {
                case 0:
                case 1:
                case 2:
                case 3:
                    if (!in_range_c(p->position.x, p->position.z)) {
                        ++p;
                        continue;
                    }
                    break;
                default:
                    if (!stage_in_range(p->position.x, p->position.z)) {
                        ++p;
                        continue;
                    }
                    break;
                }
            }
            model = stage6_group0_models[id];
            textures = stage6_group0_textures[id];
            if (camera_distance_squared(&p->position) >=
                stage6_lod_distance_0 * stage6_lod_distance_0) {
                model = stage6_group0_lod_models[id];
                textures = stage6_group0_lod_textures[id];
            }
            njSetTexture(textures);
            SKIP_CULLED_TREE(p);
            PLACE_CELL_UNSCALED(p);
            DRAW_CELL_EASY(GRIND_SQUARE_GROUP0, model, stage6_draw_distance_0);
            POP_CELL_MATRIX();
            ++p;
        }
        END_CELL_ROW();
    }
}

void draw_stage6_group1(int cell)
{
    Placement *p = stage6_group1_cells[cell];
    int id;
    Model *model;

    if (p) {
#if defined(DREAMCAST) && SHINE_SCENERY
        BEGIN_CELL_ROW(GRIND_SQUARE_GROUP1, cell, p, 0);
        while (placement_in_row(p)) {
            SKIP_CULLED_RUN(p);
#else
        while (placement_in_row(p)) {
#endif
            id = p->index;
            if (id < 0) {
                ++p;
                continue;
            }
            model = stage6_group1_models[id];
            njSetTexture(stage6_group1_textures[id]);
            PLACE_CELL_UNSCALED(p);
            DRAW_CELL_OBJECT(GRIND_SQUARE_GROUP1, model);
            POP_CELL_MATRIX();
            ++p;
        }
        END_CELL_ROW();
    }
}

void draw_stage6_group2(int cell)
{
    TaskPlacement *p = stage6_group2_cells[cell];
    Model *model;
    TextureList *textures;
    int id;

    if (p) {
        BEGIN_CELL_ROW(GRIND_SQUARE_GROUP2, cell, p, stage6_draw_distance_2);
        while (placement_in_row(p)) {
            SKIP_CULLED_RUN(p);
            id = p->index;
            if (id < 0) {
                ++p;
                continue;
            }
            if (!stage_in_range(p->position.x, p->position.z)) {
                ++p;
                continue;
            }
            model = stage6_group2_models[id];
            textures = stage6_group2_textures[id];
            if (camera_distance_squared(&p->position) >=
                stage6_lod_distance_2 * stage6_lod_distance_2) {
                model = stage6_group2_lod_models[id];
                textures = stage6_group2_lod_textures[id];
            }
            njSetTexture(textures);
            SKIP_CULLED_TREE(p);
            PLACE_CELL_SCALED(p);
            DRAW_CELL_SCALED(GRIND_SQUARE_GROUP2, model,
                             stage6_draw_distance_2);
            POP_CELL_MATRIX_EX();
            ++p;
        }
        END_CELL_ROW();
    }
}
