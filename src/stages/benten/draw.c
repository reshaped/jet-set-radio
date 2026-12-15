#include "stages/benten/district.h"
#include "stages/draw56.h"
#include "motion/uv.h"
#include "task/attract_readiness.h"

void draw_stage3_cell(int cell);
void draw_stage3_group0(int cell);
void draw_stage3_group1(int cell);
void draw_stage3_group2(int cell);
void draw_stage3_group4(int cell);

/* copy propagation is off for clear_stage3_objects and
 * delete_stage3_objects */
#pragma opt_propagation off
void clear_stage3_objects(Task *task)
{
    int cell;
    for (cell = 0; cell < STAGE3_CELL_COUNT; ++cell) {
        clear_stage3_group3(task, cell);
        clear_stage3_group5(task, cell);
        clear_stage3_group7(task, cell);
    }
    range_a_limit = stage3_saved_range_a;
    stage_distance_limit = stage3_saved_distance;
    range_c_limit = stage3_saved_range_c;
}

void delete_stage3_objects(Task *task)
{
    int cell;
    for (cell = 0; cell < STAGE3_CELL_COUNT; ++cell) {
        delete_stage3_group3(task, cell);
        delete_stage3_group5(task, cell);
        delete_stage3_npc_group(task, cell);
        delete_stage3_group7(task, cell);
    }
}
#pragma opt_propagation reset

/* common subexpression elimination is off for draw_stage3_cells alone. the
 * one expression it repeats is *visible */
#pragma opt_common_subs off
void draw_stage3_cells(Task *task)
{
    int cell = get_stage_cell();
    int *visible;

    if (cell >= 0) {
        draw_stage3_cell(cell);
        visible = stage_visibility[cell].visible;
        while (*visible >= 0) {
            draw_stage3_cell(*visible);
            ++visible;
        }
    }
}
#pragma opt_common_subs reset

void draw_stage3_cell(int cell)
{
    /* AREA_READY is a zone whose textures have loaded */
    if (stage3_area_status(benten_cell_area(cell)) == AREA_READY) {
        njControl3D(NJD_CONTROL_3D_SHADOW);
        draw_stage3_group0(cell);
        draw_stage3_group1(cell);
        draw_stage3_group2(cell);
        draw_stage3_group4(cell);
    }
}

void draw_stage3_group0(int cell)
{
    Placement *p = stage3_group0_cells[cell];
    int id;
    Model *model;
    TextureList *textures;
    float distance;

    if (p) {
        while (placement_in_row(p)) {
            get_stage_cell();
            if (stage3_cell_range[cell] &&
                !stage3_cell_range[cell](p->position.x, p->position.z)) {
                ++p;
                continue;
            }
            if (p->index < 0) {
                ++p;
                continue;
            }
            distance = camera_distance_squared(&p->position);
            id = p->index;
            /* the test above skipped a negative index, so this one always
             * passes */
            if (id >= 0) {
                model = stage3_group0_models[id];
                textures = stage3_group0_textures[id];
                if (distance >= stage3_cell_lod_distance_sq[cell]) {
                    model = stage3_group0_lod_models[id];
                    textures = stage3_group0_lod_textures[id];
                }
#ifdef NONMATCHING
            } else {
                ++p;
                continue;
#endif
            }
            njSetTexture(textures);
            place_unscaled(p);
            draw_visible_tree_easy(model, stage3_cell_draw_distance_sq[cell]);
            njPopMatrix(1);
            ++p;
        }
    }
}

void draw_stage3_group1(int cell)
{
    Placement *p = stage3_group1_cells[cell];
    int id;
    Model *model;
    TextureList *textures;

    if (p) {
        while (placement_in_row(p)) {
            get_stage_cell();
            id = p->index;
#ifdef NONMATCHING
            if (id < 0) {
                ++p;
                continue;
            }
#endif
            model = stage3_group1_models[id];
            textures = stage3_group1_textures[id];
            switch (id) {
            case 7:
            case 8:
            case 9:
            case 30:
            case 73:
                njControl3D(0x4400);
                break;
            }
            njSetTexture(textures);
            place_unscaled(p);
            draw_visible_tree_easy(model, stage3_cell_draw_distance_sq[cell]);
            njPopMatrix(1);
            njControl3D(NJD_CONTROL_3D_SHADOW);
            ++p;
        }
    }
}

void draw_stage3_group2(int cell)
{
    Stage3Placement *p = stage3_group2_cells[cell];
    int id;
    Model *model;
    TextureList *textures;

    if (p) {
        while (placement_in_row(p)) {
            if (stage3_cell_range[cell] &&
                !stage3_cell_range[cell](p->position.x, p->position.z)) {
                ++p;
                continue;
            }
            id = p->index;
            if (id < 0) {
                ++p;
                continue;
            }
            model = stage3_group2_models[id];
            textures = stage3_group2_textures[id];
            switch (id) {
            case 83:
            case 84:
                njControl3D(0x4400);
                break;
            }
            njSetTexture(textures);
            place_scaled(p);
            draw_visible_tree_scaled(model, stage3_cell_draw_distance_sq[cell]);
            njPopMatrixEx();
            njControl3D(NJD_CONTROL_3D_SHADOW);
            ++p;
        }
    }
}

void draw_stage3_group4(int cell)
{
    Stage3Placement *p = stage3_group4_cells[cell];
    int id;
    Model *model;
    TextureList *textures;
    UvAnimation *uv;

    if (p) {
        while (placement_in_row(p)) {
            if (stage3_cell_range[cell] &&
                !stage3_cell_range[cell](p->position.x, p->position.z)) {
                ++p;
                continue;
            }
            id = p->index;
            if (id < 0) {
                ++p;
                continue;
            }
            model = stage3_group4_models[id];
            textures = stage3_group4_textures[id];
            uv = stage3_group4_uv[id];
            if (uv) {
                update_uv_animation(model, uv);
            }
            njSetTexture(textures);
            place_scaled(p);
            draw_visible_tree_scaled(model, stage3_cell_draw_distance_sq[cell]);
            njPopMatrixEx();
            ++p;
        }
    }
}
