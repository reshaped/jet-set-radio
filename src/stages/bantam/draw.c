#include "stages/place56.h"
#include "stages/draw56.h"
#if defined(DREAMCAST) && SHINE_SCENERY
#include "shine_stage.h"
#endif

void draw_stage5_cell(int cell);
void draw_stage5_group0(int cell);
void draw_stage5_group1(int cell);
void draw_stage5_group2(int cell);
void draw_stage5_group3(int cell);

void clear_stage5_objects(Task *task)
{
    int cell;

    for (cell = 0; cell < STAGE5_CELL_COUNT; ++cell) {
        clear_stage5_group4(task, cell);
        delete_stage5_npc_group(task, cell);
        clear_stage5_group6(task, cell);
    }
}

/* common subexpression elimination is off for draw_stage5_cells alone. the
 * one expression it repeats is *visible */
#pragma opt_common_subs off
void draw_stage5_cells(Task *task)
{
    int cell = get_stage_cell();
    int *visible;

    if (cell >= 0) {
        BEGIN_CELL_DRAW();
#if defined(DREAMCAST) && SHINE_SCENERY
        if (shine_stage_draw(5, &cell, 1)) {
            END_CELL_DRAW();
            return;
        }
#endif
        draw_stage5_cell(cell);
        visible = stage_visibility[cell].visible;
        while (*visible >= 0) {
            draw_stage5_cell(*visible);
            ++visible;
        }
        END_CELL_DRAW();
    }
}
#pragma opt_common_subs on

void draw_stage5_cell(int cell)
{
    njControl3D(NJD_CONTROL_3D_SHADOW);
    draw_stage5_group0(cell);
    draw_stage5_group1(cell);
    draw_stage5_group2(cell);
    njControl3D(NJD_CONTROL_3D_TRANS_MODIFIER);
    draw_stage5_group3(cell);
}

void draw_stage5_group0(int cell)
{
    Placement *p = stage5_group0_cells[cell];
    int id;
    Model *model;
    TextureList *textures;

    if (p) {
        BEGIN_CELL_ROW(BANTAM_GROUP0, cell, p, stage5_draw_distance_0);
        while (placement_in_row(p)) {
            SKIP_CULLED_RUN(p);
            id = p->index;
            if (id < 0) {
                ++p;
                continue;
            }
            model = stage5_group0_models[id];
            textures = stage5_group0_textures[id];
            if (camera_distance_squared(&p->position) >=
                stage5_lod_distance_0 * stage5_lod_distance_0) {
                model = stage5_group0_lod_models[id];
                textures = stage5_group0_lod_textures[id];
            }
            njSetTexture(textures);
            SKIP_CULLED_TREE(p);
            PLACE_CELL_UNSCALED(p);
            DRAW_CELL_EASY(BANTAM_GROUP0, model, stage5_draw_distance_0);
            POP_CELL_MATRIX();
            ++p;
        }
        END_CELL_ROW();
    }
}

void draw_stage5_group1(int cell)
{
    Placement *p = stage5_group1_cells[cell];
    int id;
    Model *model;
    TextureList *textures;

    if (p) {
        BEGIN_CELL_ROW(BANTAM_GROUP1, cell, p, stage5_draw_distance_1);
        while (placement_in_row(p)) {
            SKIP_CULLED_RUN(p);
            id = p->index;
            if (id < 0) {
                ++p;
                continue;
            }
            model = stage5_group1_models[id];
            textures = stage5_group1_textures[id];
            if (camera_distance_squared(&p->position) >=
                stage5_lod_distance_1 * stage5_lod_distance_1) {
                model = stage5_group1_lod_models[id];
                textures = stage5_group1_lod_textures[id];
            }
            njSetTexture(textures);
            SKIP_CULLED_TREE(p);
            PLACE_CELL_UNSCALED(p);
            DRAW_CELL_EASY(BANTAM_GROUP1, model, stage5_draw_distance_1);
            POP_CELL_MATRIX();
            ++p;
        }
        END_CELL_ROW();
    }
}

void draw_stage5_group2(int cell)
{
    TaskPlacement *p = stage5_group2_cells[cell];
    int id;
    Model *model;
    TextureList *textures;

    if (p) {
        BEGIN_CELL_ROW(BANTAM_GROUP2, cell, p, stage5_draw_distance_2);
        while (placement_in_row(p)) {
            SKIP_CULLED_RUN(p);
            id = p->index;
            if (id < 0) {
                ++p;
                continue;
            }
            model = stage5_group2_models[id];
            textures = stage5_group2_textures[id];
            if (camera_distance_squared(&p->position) >=
                stage5_lod_distance_2 * stage5_lod_distance_2) {
                model = stage5_group2_lod_models[id];
                textures = stage5_group2_lod_textures[id];
            }
            njSetTexture(textures);
            SKIP_CULLED_TREE(p);
            PLACE_CELL_SCALED(p);
            DRAW_CELL_SCALED(BANTAM_GROUP2, model, stage5_draw_distance_2);
            POP_CELL_MATRIX_EX();
            ++p;
        }
        END_CELL_ROW();
    }
}

/* stage5_group3_cells holds modifier volumes, whose models are
 * stage5_group4_models. the model tables number groups 3 and 4 the other
 * way: stage5_group4_cells takes stage5_group3_models */
void draw_stage5_group3(int cell)
{
    Placement *p = stage5_group3_cells[cell];
    int id;
    Model *model;

    if (p) {
        BEGIN_SHADOW_ROW(BANTAM_GROUP3, cell, p, stage5_draw_distance_4);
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
            if (camera_distance_squared(&p->position) >=
                stage5_draw_distance_4 * stage5_draw_distance_4) {
                ++p;
                continue;
            }
            model = stage5_group4_models[id];
            SKIP_REPEATED_SHADOW(BANTAM_GROUP3, p, model);
            place_unscaled(p);
            scenery_modifier_draw(model);
            njPopMatrix(1);
            ++p;
        }
    }
}
