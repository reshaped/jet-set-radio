#pragma opt_common_subs off
#include "stages/view.h"
#include "stages/resources.h"
#include "stages/stage_time.h"
#include "draw/matrix.h"
#include "stages/group.h"
#include "stages/draw.h"
#include "stages/kogane/district.h"
#include "task/attract_readiness.h"
#if defined(DREAMCAST) && SHINE_SCENERY
#include "shine_stage.h"
#endif

/* groups 0 and 2 draw their LOD models beyond 400 and 300 units of the
 * camera. stage_detail_scale scales both squared distances */
#define GROUP0_LOD_DISTANCE_SQ 160000.0F
#define GROUP2_LOD_DISTANCE_SQ 90000.0F

void draw_stage2_cell(int cell);
void draw_stage2_special(void);
void draw_stage2_group0(int cell);
void draw_stage2_group1(int cell);
void draw_stage2_group2(int cell);
void draw_stage2_group4(int cell);

void draw_stage2_cells(Task *task)
{
    int cell;
    int *visible;

    if (stage_backdrop_active) {
        njControl3D(0);
        draw_stage2_special();
    }
    cell = get_stage_cell();
    if (cell >= 0) {
        BEGIN_CELL_DRAW();
#if defined(DREAMCAST) && SHINE_SCENERY
        if (shine_stage_draw(2, &cell, 1)) {
            END_CELL_DRAW();
            return;
        }
#endif
        draw_stage2_cell(cell);
        visible = stage_visibility[cell].visible;
        while (*visible >= 0) {
            draw_stage2_cell(*visible);
            ++visible;
        }
        END_CELL_DRAW();
    }
}

void draw_stage2_cell(int cell)
{
    if (stage2_area_status(kogane_cell_area(cell)) == AREA_READY) {
        njControl3D(NJD_CONTROL_3D_SHADOW);
        draw_stage2_group0(cell);
        draw_stage2_group1(cell);
        draw_stage2_group2(cell);
        njControl3D(NJD_CONTROL_3D_TRANS_MODIFIER);
        draw_stage2_group4(cell);
    }
}

static inline void place_scaled(ScaledPlacement *p)
{
    njPushMatrixEx();
    njTranslateEx(&p->position);
    njRotateXYZ(0, p->rotation.x, p->rotation.y, p->rotation.z);
    scale_matrix(p->scale.x, p->scale.y, p->scale.z);
}

void draw_stage2_special(void)
{
    Model *model;
    ScaledPlacement *p = stage2_special;
    int id;

    if (p) {
        while (placement_in_row(p)) {
            id = p->index;
            if (id >= 0) {
                model = stage2_group0_models[id];
                njSetTexture(stage2_group0_textures[id]);
                place_scaled(p);
                draw_visible_tree_scaled(model, stage_distance_limit);
                njPopMatrixEx();
            }
            ++p;
        }
    }
}

#pragma opt_common_subs on
void draw_stage2_group0(int cell)
{
    ScaledPlacement *p = stage2_group0_cells[cell];
    Model *model;
    int id;
    float distance;
    TextureList *textures;

    if (p) {
        BEGIN_CELL_ROW(KOGANE_GROUP0, cell, p, stage_distance_limit);
        while (placement_in_row(p)) {
            SKIP_CULLED_RUN(p);
            if (!stage_in_range(p->position.x, p->position.z)) {
                ++p;
                continue;
            }
            distance = camera_distance_squared(&p->position);
            id = p->index;
            if (id >= 0) {
                if (distance < stage_detail_scale * GROUP0_LOD_DISTANCE_SQ) {
                    model = stage2_group0_models[id];
                    textures = stage2_group0_textures[id];
                } else {
                    model = stage2_group0_lod_models[id];
                    textures = stage2_group0_lod_textures[id];
                }
                njSetTexture(textures);
                SKIP_CULLED_TREE(p);
                PLACE_CELL_SCALED(p);
                DRAW_CELL_SCALED(KOGANE_GROUP0, model, stage_distance_limit);
                POP_CELL_MATRIX_EX();
            }
            ++p;
        }
        END_CELL_ROW();
    }
}

static inline void place_stage2(Stage2Placement *p)
{
    njPushMatrixEx();
    njTranslateEx(&p->position);
    njRotateXYZ(0, p->rotation.x, p->rotation.y, p->rotation.z);
}

void draw_stage2_group1(int cell)
{
    Stage2Placement *p = stage2_group1_cells[cell];
    Model *model;
    int id;
    if (p) {
        BEGIN_CELL_ROW(KOGANE_GROUP1, cell, p, range_c_limit);
        while (placement_in_row(p)) {
            SKIP_CULLED_RUN(p);
            if (!in_range_c(p->position.x, p->position.z)) {
                ++p;
                continue;
            }
            id = p->index;
            if (id >= 0) {
                model = stage2_group1_models[id];
                njSetTexture(stage2_group1_textures[id]);
                SKIP_CULLED_TREE(p);
                PLACE_CELL_STAGE2(p);
                DRAW_CELL_EASY(KOGANE_GROUP1, model, range_c_limit);
                POP_CELL_MATRIX_EX();
            }
            ++p;
        }
        END_CELL_ROW();
    }
}

void draw_stage2_group2(int cell)
{
    ScaledPlacement *p = stage2_group2_cells[cell];
    Model *model;
    int id;
    float distance;
    TextureList *textures;

    if (p) {
        BEGIN_CELL_ROW(KOGANE_GROUP2, cell, p, 0);
        while (placement_in_row(p)) {
            SKIP_CULLED_RUN(p);
            if (!stage_in_range(p->position.x, p->position.z)) {
                ++p;
                continue;
            }
            distance = camera_distance_squared(&p->position);
            id = p->index;
            if (id >= 0) {
                if (distance < stage_detail_scale * GROUP2_LOD_DISTANCE_SQ) {
                    model = stage2_group2_models[id];
                    textures = stage2_group2_textures[id];
                } else {
                    model = stage2_group2_lod_models[id];
                    textures = stage2_group2_lod_textures[id];
                }
                njSetTexture(textures);
                SKIP_CULLED_TREE(p);
                PLACE_CELL_SCALED(p);
                DRAW_CELL_OBJECT(KOGANE_GROUP2, model);
                POP_CELL_MATRIX_EX();
            }
            ++p;
        }
        END_CELL_ROW();
    }
}

void draw_stage2_group4(int cell)
{
    Stage2Placement *p = stage2_group4_cells[cell];
    Model *model;
    int id;

    if (p) {
        BEGIN_SHADOW_ROW(KOGANE_GROUP4, cell, p, 0);
        while (placement_in_row(p)) {
            SKIP_CULLED_RUN(p);
            if (!in_range_c(p->position.x, p->position.z)) {
                ++p;
                continue;
            }
            id = p->index;
            if (id >= 0) {
                model = stage2_group4_models[id];
                place_stage2(p);
                scenery_modifier_draw(model);
                njPopMatrixEx();
            }
            ++p;
        }
    }
}
