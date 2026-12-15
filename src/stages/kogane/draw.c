#pragma opt_common_subs off
#include "stages/view.h"
#include "stages/resources.h"
#include "stages/stage_time.h"
#include "draw/matrix.h"
#include "stages/group.h"
#include "stages/draw.h"
#include "stages/kogane/district.h"
#include "task/attract_readiness.h"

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
        draw_stage2_cell(cell);
        visible = stage_visibility[cell].visible;
        while (*visible >= 0) {
            draw_stage2_cell(*visible);
            ++visible;
        }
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
        while (placement_in_row(p)) {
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
                place_scaled(p);
                draw_visible_tree_scaled(model, stage_distance_limit);
                njPopMatrixEx();
            }
            ++p;
        }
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
        while (placement_in_row(p)) {
            if (!in_range_c(p->position.x, p->position.z)) {
                ++p;
                continue;
            }
            id = p->index;
            if (id >= 0) {
                model = stage2_group1_models[id];
                njSetTexture(stage2_group1_textures[id]);
                place_stage2(p);
                draw_visible_tree_easy(model, range_c_limit);
                njPopMatrixEx();
            }
            ++p;
        }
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
        while (placement_in_row(p)) {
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
                place_scaled(p);
                draw_stage_object(model);
                njPopMatrixEx();
            }
            ++p;
        }
    }
}

void draw_stage2_group4(int cell)
{
    Stage2Placement *p = stage2_group4_cells[cell];
    Model *model;
    int id;

    if (p) {
        while (placement_in_row(p)) {
            if (!in_range_c(p->position.x, p->position.z)) {
                ++p;
                continue;
            }
            id = p->index;
            if (id >= 0) {
                model = stage2_group4_models[id];
                place_stage2(p);
                njCnkModDrawScenery(model);
                njPopMatrixEx();
            }
            ++p;
        }
    }
}
