#include "stages/draw.h"

/* groups 0 and 2 draw their LOD models beyond 600 units of the camera.
 * stage_detail_scale scales the squared distance */
#define LOD_DISTANCE_SQ 360000.0F

/* draw_stage1_single culls each mesh whose center lies deeper than this in
 * view */
#define SINGLE_DEPTH_LIMIT 10000.0F

void draw_stage1_special(int area)
{
    Placement **list;
    Placement *p;
    Model *model;
    int id;

    if (area == 3) {
        list = stage1_special;
    } else {
        return;
    }
    if (list) {
        while ((p = *list) != 0) {
            id = p->index;
            if (id >= 0) {
                model = stage1_group0_models[id];
                njSetTexture(stage1_group0_textures[id]);
                place_model(p);
                draw_visible_tree_easy(model, stage_distance_limit);
                njPopMatrixEx();
            }
            ++list;
        }
    }
}

void draw_stage1_group0(int cell)
{
    Placement **list = stage1_group0_cells[cell];
    Model *model;
    Placement *p;
    int id;
    float distance;
    TextureList *textures;

    if (list) {
        while ((p = *list) != 0) {
            if (!stage_in_range(p->position.x, p->position.z)) {
                ++list;
                continue;
            }
            if (!stage_in_view(&p->position)) {
                ++list;
                continue;
            }
            distance = camera_distance_squared(&p->position);
            id = p->index;
            if (id >= 0) {
                if (distance < stage_detail_scale * LOD_DISTANCE_SQ) {
                    model = stage1_group0_models[id];
                    textures = stage1_group0_textures[id];
                } else {
                    model = stage1_group0_lod_models[id];
                    textures = stage1_group0_lod_textures[id];
                }
                njSetTexture(textures);
                place_model(p);
                draw_visible_tree_easy(model, stage_distance_limit);
                njPopMatrixEx();
            }
            ++list;
        }
    }
}

void draw_stage1_single(void)
{
    Placement **list = stage1_single;
    Placement *p;
    Model *model;
    int id;

    if (list) {
        while ((p = *list) != 0) {
            id = p->index;
            if (id >= 0) {
                model = stage1_group1_models[id];
                njSetTexture(stage1_group1_textures[id]);
                place_model(p);
                draw_visible_tree_easy(model, SINGLE_DEPTH_LIMIT);
                njPopMatrixEx();
            }
            ++list;
        }
    }
}

void draw_stage1_group2(int cell)
{
    Placement **list = stage1_group2_cells[cell];
    Model *model;
    Placement *p;
    int id;
    float distance;
    TextureList *textures;

    if (list) {
        while ((p = *list) != 0) {
            distance = camera_distance_squared(&p->position);
            id = p->index;
            if (id >= 0) {
                if (distance < stage_detail_scale * LOD_DISTANCE_SQ) {
                    model = stage1_group2_models[id];
                    textures = stage1_group2_textures[id];
                } else {
                    model = stage1_group2_lod_models[id];
                    textures = stage1_group2_lod_textures[id];
                }
                njSetTexture(textures);
                place_model(p);
                draw_stage_object(model);
                njPopMatrixEx();
            }
            ++list;
        }
    }
}
