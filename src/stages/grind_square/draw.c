#include "stages/place56.h"
#include "stages/draw56.h"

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
    for (cell = 0; cell < STAGE6_CELL_COUNT; ++cell) {
        draw_stage6_cell(cell);
    }
}

#pragma opt_common_subs off
void draw_stage6_cells(Task *task)
{
    int cell = get_stage_cell();
    int *visible;

    if (cell >= 0) {
        draw_stage6_cell(cell);
        visible = stage_visibility[cell].visible;
        while (*visible >= 0) {
            draw_stage6_cell(*visible);
            ++visible;
        }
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
        while (placement_in_row(p)) {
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
            place_unscaled(p);
            draw_visible_tree_easy(model, stage6_draw_distance_0);
            njPopMatrix(1);
            ++p;
        }
    }
}

void draw_stage6_group1(int cell)
{
    Placement *p = stage6_group1_cells[cell];
    int id;
    Model *model;

    if (p) {
        while (placement_in_row(p)) {
            id = p->index;
            if (id < 0) {
                ++p;
                continue;
            }
            model = stage6_group1_models[id];
            njSetTexture(stage6_group1_textures[id]);
            place_unscaled(p);
            draw_stage_object(model);
            njPopMatrix(1);
            ++p;
        }
    }
}

void draw_stage6_group2(int cell)
{
    TaskPlacement *p = stage6_group2_cells[cell];
    Model *model;
    TextureList *textures;
    int id;

    if (p) {
        while (placement_in_row(p)) {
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
            place_scaled(p);
            draw_visible_tree_scaled(model, stage6_draw_distance_2);
            njPopMatrixEx();
            ++p;
        }
    }
}
