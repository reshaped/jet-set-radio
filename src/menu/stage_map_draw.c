#include "timing.h"
#include "game.h"
#include "menu/garage_assets.h"
#include "draw/screen.h"
#include "text/menu.h"
#include "textures/interface.h"
#include "draw/matrix.h"
#include "menu/stage_map.h"
#include "draw/chunk_light.h"
#include "event/letterbox.h"
#include "menu/menu_render.h"
#include "draw/sprites.h"
#include "text/text.h"

void draw_map_cover(StageMap *map);

void draw_stage_map(StageMap *map)
{
    MapModels model_refs = map_models;
    Model *models[MAP_MARKERS];
    MapMotions motion_refs = map_motions;
    Motion *motions[MAP_MARKERS];
    RenderScreen screen;
    View view;
    float matrix[4][4];
    Bar bar;
    Task *bars = find_task(TASK_LETTERBOX);
    const char *label = 0, *description = 0;
    float label_x, label_y;
    unsigned i;

    position_sprites(map_background, 0, 0, -30000);
    draw_sprites(&garage_00_set_000, map_background);

    for (i = 0; i < 24; ++i) {
        models[i] = *model_refs.refs[i];
        motions[i] = *motion_refs.refs[i];
    }

    init_game_screen(&screen, 450, 320, 240);
    njSetScreen(&screen);
    njGetMatrix(MATRIX_ARG(matrix));
    njInitView(&view);
    njSetView(&view);
    njControl3D(0);
    njCnkSetSimpleLight(1, 1, 1);
    njCnkSetSimpleLightIntensity(1, 0.5F);
    njCnkSetSimpleLightColor(1, 1, 1);
    set_chunk_light_direction(1, 1, 1);
    set_chunk_light_intensity(1, 0.5F);
    set_chunk_light_colors(0xffffffff, 0xff808080);
    njPushMatrixEx();
    for (i = 0; i < 24; ++i) {
        if (map->marker_states[i] != MARKER_HIDDEN && models[i] && motions[i]) {
            njPushMatrixEx();
            translate((*map_anchors[i])->position.x - 320,
                      (*map_anchors[i])->position.y + 240, -500);
            if (!map->show_cover && i == map->selected) {
                njPushMatrixEx();
                translate(0, 0, 2);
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
    }
    njPopMatrixEx();
    njSetMatrix(0, MATRIX_ARG(matrix));
    init_game_screen(&screen, 450, 320, 240);
    njSetScreen(&screen);
    set_text_font(0);

    if (map->show_cover) {
        draw_map_cover(map);
    } else {
        /* the callout follows the selected marker even when it is
         * MARKER_HIDDEN, as when no marker is open */
        Model *marker = *map_anchors[map->selected];
        float x = marker->position.x, y = -marker->position.y;
        SpriteList *callout;

        if (x < 320) {
            if (marker->position.y < -240) {
                callout = map_lower_left;
                label_x = x + 148;
                label_y = y - 82;
            } else {
                callout = map_upper_left;
                label_x = x + 148;
                label_y = y + 82;
            }
        } else {
            if (marker->position.y < -240) {
                callout = map_lower_right;
#if defined(JGR_EU) || defined(JGR_JP)
                label_x = x - 146;
#else
                label_x = x - 148;
#endif
                label_y = y - 82;
            } else {
                callout = map_upper_right;
#if defined(JGR_EU) || defined(JGR_JP)
                label_x = x - 145;
#else
                label_x = x - 148;
#endif
                label_y = y + 82;
            }
        }
        position_sprites(callout, x, y, -4);
        draw_sprites(&garage_00_set_000, callout);

        switch (map->selected) {
        case MARKER_SHIBUYA_1:
            label = map_text[8];
            description = map_text[7];
            break;
        case MARKER_SHIBUYA_GRAFFITI:
            label = map_text[22];
            description = map_text[23];
            break;
        case MARKER_SHIBUYA_2:
            label = map_text[9];
            description = map_text[7];
            break;
        case MARKER_SHIBUYA_TECHNIQUE:
            label = map_text[24];
            description = map_text[25];
            break;
        case MARKER_SHIBUYA_3:
            label = map_text[10];
            description = map_text[7];
            break;
        case MARKER_SHIBUYA_CRUSH:
            label = map_text[26];
            description = map_text[27];
            break;
        case MARKER_SHIBUYA_4:
            label = map_text[11];
            description = map_text[7];
            break;
        case MARKER_KOGANE_1:
            label = map_text[12];
            description = map_text[7];
            break;
        case MARKER_KOGANE_GRAFFITI:
            label = map_text[22];
            description = map_text[23];
            break;
        case MARKER_KOGANE_2:
            label = map_text[13];
            description = map_text[7];
            break;
        case MARKER_KOGANE_TECHNIQUE:
            label = map_text[24];
            description = map_text[25];
            break;
        case MARKER_KOGANE_3:
            label = map_text[14];
            description = map_text[7];
            break;
        case MARKER_KOGANE_CRUSH:
            label = map_text[26];
            description = map_text[27];
            break;
        case MARKER_KOGANE_4:
            label = map_text[15];
            description = map_text[7];
            break;
        case MARKER_BENTEN_1:
            label = map_text[16];
            description = map_text[7];
            break;
        case MARKER_BENTEN_GRAFFITI:
            label = map_text[22];
            description = map_text[23];
            break;
        case MARKER_BENTEN_2:
            label = map_text[17];
            description = map_text[7];
            break;
        case MARKER_BENTEN_TECHNIQUE:
            label = map_text[24];
            description = map_text[25];
            break;
        case MARKER_BENTEN_3:
            label = map_text[18];
            description = map_text[7];
            break;
        case MARKER_BENTEN_CRUSH:
            label = map_text[26];
            description = map_text[27];
            break;
        case MARKER_BENTEN_4:
            label = map_text[19];
            description = map_text[7];
            break;
        case MARKER_BENTEN_5:
            label = map_text[20];
            description = map_text[7];
            break;
        case MARKER_FINAL:
            label = map_text[21];
            description = map_text[7];
            break;
        case MARKER_GRIND_CITY:
            label = map_text[65];
            description = map_text[67];
            break;
        default:
            label = 0;
            description = 0;
            break;
        }
    }

    if (bars) {
        get_letterbox_bar(&bar, 0);
        position_sprites(garage_borders, 0, bar.height - bar.limit, -0.8F);
        draw_sprite(&garage_00_set_000, garage_borders, 0);
        position_sprites(garage_borders, 0, bar.limit - bar.height, -0.8F);
        draw_sprite(&garage_00_set_000, garage_borders, 1);
        position_sprites(map_caption, 0, bar.height - bar.limit, -0.5F);
        draw_sprites(&garage_00_set_000, map_caption);
        if (description) {
            int left = (640 - plain_full_width(description)) / 2;
            int y = 409 + bar.limit - bar.height;
            unsigned color = 0xfff0f0f0;
            draw_text(left, y, -0.5F, description, color);
        }
    }
    if (label) {
        set_text_font(1);
#ifdef JGR_JP
        if (language == LANGUAGE_JAPANESE) {
            draw_font_text(label_x - full_text_width(label, 0.375F) / 2,
                           label_y - 9, -0.5F, label, 0xff000000, 0.375F,
                           0.75F);
        } else
#endif
        {
            draw_scaled_color_text(label_x - full_text_width(label, 0.75F) / 2,
                                   label_y - 9, -0.5F, label, 0xff000000,
                                   0.75F);
        }
    }
}

void destroy_stage_map_task(Task *task)
{
}

#pragma opt_common_subs off
void draw_map_cover(StageMap *map)
{
    RenderScreen screen;
    View view;
    float matrix[4][4];

    init_game_screen(&screen, 450, 320, 240);
    njSetScreen(&screen);
    njGetMatrix(MATRIX_ARG(matrix));
    njInitView(&view);
    njSetView(&view);
    njControl3D(0);
    njCnkSetEasyLight(1, 1, 1);
    njCnkSetEasyLightIntensity(1, 0.5F);
    njCnkSetEasyLightColor(1, 1, 1);
    njPushMatrix(0);
    translate(0, 0, -2);
    scale_matrix(0.0525F, 0.0525F, 0.0525F);
    njCnkEasyDrawObject(map_cover);
    njPopMatrix(1);
    njSetMatrix(0, MATRIX_ARG(matrix));
    init_game_screen(&screen, 450, 320, 240);
    njSetScreen(&screen);
}
