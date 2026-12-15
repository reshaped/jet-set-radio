#include "timing.h"
#include "game.h"
#include "menu/garage_assets.h"
#include "draw/screen.h"
#include "menu/stage_map.h"
#include "text/menu.h"
#include "textures/interface.h"
#include "draw/matrix.h"
#include "menu/garage_map.h"
#include "draw/chunk_light.h"
#include "event/letterbox.h"
#include "draw/sprites.h"
#include "text/text.h"
#include "menu/menu_render.h"

void draw_garage_map(StageMap *map)
{
    GarageMapModels model_refs = garage_map_models;
    Model *models[GRIND_CITY_MARKERS];
    GarageMapMotions motion_refs = garage_map_motions;
    Motion *motions[GRIND_CITY_MARKERS];
    RenderScreen screen;
    View view;
    float matrix[4][4];
    Bar top;
    Task *bars = find_task(TASK_LETTERBOX);
    const char *label = 0, *description = 0;
    SpriteList *callout;
    float x, y, label_x, label_y;
    unsigned i;

    position_sprites(garage_map_background, 0.0F, 0.0F, -30000.0F);
    draw_sprites(&garage_00_set_000, garage_map_background);
    for (i = 0; i < GRIND_CITY_MARKERS; ++i) {
        models[i] = *model_refs.slots[i];
        motions[i] = *motion_refs.slots[i];
    }
    init_game_screen(&screen, 450, 320, 240);
    njSetScreen(&screen);
    njGetMatrix(MATRIX_ARG(matrix));
    njInitView(&view);
    njSetView(&view);
    njControl3D(0);
    njCnkSetSimpleLight(1.0F, 1.0F, 1.0F);
    njCnkSetSimpleLightIntensity(1.0F, 0.5F);
    njCnkSetSimpleLightColor(1.0F, 1.0F, 1.0F);
    set_chunk_light_direction(1.0F, 1.0F, 1.0F);
    set_chunk_light_intensity(1.0F, 0.5F);
    set_chunk_light_colors(0xffffffff, 0xff808080);
    njPushMatrixEx();
    for (i = 0; i < GRIND_CITY_MARKERS; ++i) {
        if (map->marker_states[i] == MARKER_HIDDEN) {
            continue;
        }
        if (!models[i] || !motions[i]) {
            continue;
        }
        njPushMatrixEx();
        translate((*garage_map_anchors[i])->position.x + -320.0F,
                  (*garage_map_anchors[i])->position.y + 240.0F, -500.0F);
        if (!map->show_cover && i == map->selected) {
            njPushMatrixEx();
            translate(0.0F, 0.0F, 2.0F);
            scale_matrix(SELECTED_MARKER_SCALE, SELECTED_MARKER_SCALE,
                         SELECTED_MARKER_SCALE);
            draw_motion(models[i], motions[i], map->frames[i], MESH_SIMPLE);
            advance_motion(motions[i], &map->frames[i], MOTION_STEP,
                           MOTION_LOOP);
            njPopMatrixEx();
        } else {
            scale_matrix(MARKER_SCALE, MARKER_SCALE, MARKER_SCALE);
            draw_toon_object(models[i]);
        }
        njPopMatrixEx();
    }
    njPopMatrixEx();
    njSetMatrix(0, MATRIX_ARG(matrix));
    init_game_screen(&screen, 450, 320, 240);
    njSetScreen(&screen);
    set_text_font(0);
    x = (*garage_map_anchors[map->selected])->position.x;
    y = -(*garage_map_anchors[map->selected])->position.y;
    if (x < 320.0F) {
        if ((*garage_map_anchors[map->selected])->position.y < -240.0F) {
            label_x = x + 148.0F;
            label_y = y + -82.0F;
            callout = map_lower_left;
        } else {
            label_x = x + 148.0F;
            label_y = y + 82.0F;
            callout = map_upper_left;
        }
    } else {
        if ((*garage_map_anchors[map->selected])->position.y < -240.0F) {
            label_x = x + -148.0F;
            label_y = y + -82.0F;
            callout = map_lower_right;
        } else {
            label_x = x + -148.0F;
            label_y = y + 82.0F;
            callout = map_upper_right;
        }
    }
    position_sprites(callout, x, y, -4.0F);
    draw_sprites(&garage_00_set_000, callout);
    switch (map->selected) {
    case MARKER_BANTAM:
        label = map_text[63];
        description = map_text[7];
        break;
    case MARKER_GRIND_SQUARE:
        label = map_text[64];
        description = map_text[7];
        break;
    case MARKER_BANTAM_GRAFFITI:
    case MARKER_SQUARE_GRAFFITI:
        label = map_text[22];
        description = map_text[23];
        break;
    case MARKER_BANTAM_TECHNIQUE:
    case MARKER_SQUARE_TECHNIQUE:
        label = map_text[24];
        description = map_text[25];
        break;
    case MARKER_BANTAM_CRUSH:
    case MARKER_SQUARE_CRUSH:
        label = map_text[26];
        description = map_text[27];
        break;
    case MARKER_TOKYO:
        label = map_text[66];
        description = map_text[68];
        break;
    }
    if (bars) {
        get_letterbox_bar(&top, 0);
        position_sprites(garage_borders, 0, top.height - top.limit, -0.8F);
        draw_sprite(&garage_00_set_000, garage_borders, 0);
        position_sprites(garage_borders, 0, top.limit - top.height, -0.8F);
        draw_sprite(&garage_00_set_000, garage_borders, 1);
        position_sprites(garage_map_title, 0, top.height - top.limit, -0.5F);
        draw_sprites(&garage_00_set_000, garage_map_title);
        if (description) {
            int left = (640 - plain_full_width(description)) / 2;
            int baseline = 409.0F + top.limit - top.height;
            draw_text(left, baseline, -0.5F, description, 0xfff0f0f0);
        }
    }
    if (label) {
        int half_width;
        set_text_font(1);
#ifdef JGR_JP
        if (language == LANGUAGE_JAPANESE) {
            half_width = full_text_width(label, 0.375F) / 2;
            draw_font_text(label_x - half_width, label_y + -9.0F, -0.5F, label,
                           0xff000000, 0.375F, 0.75F);
        } else
#endif
        {
            half_width = full_text_width(label, 0.75F) / 2;
            draw_scaled_color_text(label_x - half_width, label_y + -9.0F, -0.5F,
                                   label, 0xff000000, 0.75F);
        }
    }
}

void destroy_garage_map_task(Task *task)
{
}
