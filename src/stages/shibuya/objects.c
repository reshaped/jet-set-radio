#pragma opt_common_subs off
#include "stages/draw.h"

/* group 3 placements draw within 650 units of the camera. they draw their
 * LOD models beyond 300. stage_detail_scale scales the LOD's squared
 * distance */
#define DRAW_DISTANCE_SQ 422500.0F
#define LOD_DISTANCE_SQ 90000.0F

void draw_stage1_group3(int cell)
{
    Placement *p = stage1_group3_cells[cell];
    Model *model;
    int id;
    float distance;
    TextureList *textures;

    if (p) {
        while (p->index > -2) {
            id = p->index;
            if (id >= 0) {
                distance = camera_distance_squared(&p->position);
                if (distance > DRAW_DISTANCE_SQ) {
                    ++p;
                    continue;
                }
                if (!stage_in_view(&p->position)) {
                    ++p;
                    continue;
                }
                if (distance < stage_detail_scale * LOD_DISTANCE_SQ) {
                    model = stage1_group3_models[id];
                    textures = stage1_group3_textures[id];
                } else {
                    model = stage1_group3_lod_models[id];
                    textures = stage1_group3_lod_textures[id];
                }
                njSetTexture(textures);
                place_model(p);
                switch (id) {
                case 46:
                case 47:
                case 48:
                case 49:
                case 50:
                case 51:
                case 52:
                    njControl3D(0x4000);
                    draw_visible_tree_simple(model, stage_distance_limit);
                    break;
                default:
                    draw_visible_tree_easy(model, stage_distance_limit);
                    break;
                }
                njPopMatrixEx();
            }
            ++p;
        }
    }
}

void draw_stage1_group5(int cell)
{
    Placement *p = stage1_group5_cells[cell];
    Model *model;
    int id;

    if (p) {
        BEGIN_SHADOW_ROW(SHIBUYA_GROUP5, cell, p, 0);
        while (p->index > -2) {
            SKIP_CULLED_RUN(p);
            if (!in_range_c(p->position.x, p->position.z)) {
                ++p;
                continue;
            }
            id = p->index;
            if (id >= 0) {
                model = stage1_group5_models[id];
                SKIP_REPEATED_SHADOW(SHIBUYA_GROUP5, p, model);
                place_model(p);
                scenery_modifier_draw(model);
                njPopMatrixEx();
            }
            ++p;
        }
    }
}
