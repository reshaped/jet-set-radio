#include "menu/results.h"
#include "draw/screen.h"
#include "motion/motion.h"
#include "menu/menu_render.h"
#ifdef NONMATCHING
#include "midpoint.h"
#endif

/* slots of game_buffer, which holds GAME.AFS member 0 */
extern Model *result_clear_title_model, *result_alt_title_model,
    *result_special_title_model, *result_record_model;
extern KeyMotion *result_clear_title_motion, *result_alt_title_motion,
    *result_special_title_motion, *result_record_motion;

static inline void result_light(float direct, float ambient)
{
    njCnkSetEasyLight(1, 1, 1);
    njCnkSetEasyLightIntensity(direct, ambient);
    njCnkSetEasyLightColor(1, 1, 1);
}

void draw_result_title(int layout, int frame, Vec3 position, float scale)
{
    RenderScreen screen;
    View view;
    float saved[4][4];
    Model *model;
    KeyMotion *motion;

    init_game_screen(&screen, 500, 320, 240);
    switch (layout) {
    case LAYOUT_STORY:
    case LAYOUT_CHALLENGE:
    case LAYOUT_GRAFFITI:
    case LAYOUT_CRUSH:
        model = result_clear_title_model;
        motion = result_clear_title_motion;
        break;
    case LAYOUT_TECHNIQUE:
        model = result_alt_title_model;
        motion = result_alt_title_motion;
        break;
#ifndef __MWERKS__
    default:
        return;
#endif
    }
    switch (get_play_state()) {
    case PLAY_RACE:
    case PLAY_UNUSED_7:
    case PLAY_JET_CRUSH:
        model = result_special_title_model;
        motion = result_special_title_motion;
        break;
    }
    njSetScreen(&screen);
    njGetMatrix(MATRIX_ARG(saved));
    njInitView(&view);
    njSetView(&view);
    njControl3D(0);
    result_light(1 / scale, 0.5F / scale);
    njPushMatrix(0);
    njTranslate(0, position.x, position.y, position.z);
    njScale(0, scale, scale, scale);
    if ((unsigned)frame < motion->frames) {
        njCnkEasyDrawMotion(model, motion, frame);
    } else {
        njCnkEasyDrawObject(model);
    }
    njPopMatrix(1);
    njSetMatrix(0, MATRIX_ARG(saved));
    init_game_screen(&screen, 500, 320, 240);
    njSetScreen(&screen);
}

static inline unsigned three_cycles(unsigned frames)
{
    unsigned count = frames << 1;
    count += frames;
    return count;
}

void draw_result_ranks(int rank, unsigned frame, Vec3 position, float scale)
{
    RenderScreen screen;
    View view;
    float saved[4][4];
    Model *model;
    KeyMotion *award, *normal;
    int i = 0;

    init_game_screen(&screen, 500, 320, 240);
#ifdef NONMATCHING
    if (rank < 0 || rank >= 6) {
        return;
    }
#endif
    award = *rank_award_motions[rank];
    normal = *rank_motions[rank];
#ifdef NONMATCHING
    if (!award || !normal || normal->frames == 0 || award->frames == 0) {
        return;
    }
#endif
    njSetScreen(&screen);
    njGetMatrix(MATRIX_ARG(saved));
    njInitView(&view);
    njSetView(&view);
    njControl3D(0);
    njPushMatrix(0);
    njTranslate(0, position.x, position.y, position.z);
    njScale(0, scale, scale, scale);

    while (rank_models[i]) {
        result_light(1 / scale, 1 / scale);
        model = *rank_models[i];
        if (i == rank) {
            if (frame < three_cycles(normal->frames)) {
                njCnkEasyDrawMotion(model, normal,
                                    (int)(frame % normal->frames));
            } else {
                unsigned award_frame;

                njPushMatrixEx();
                njTranslate(0, 0, 0, 1);
                award_frame = frame - three_cycles(normal->frames);
                if (award_frame >= award->frames) {
                    award_frame = award->frames - 1;
                }
                njCnkEasyDrawMotion(model, award, (int)award_frame);
                njPopMatrixEx();
            }
        } else if (frame < three_cycles(normal->frames)) {
            njCnkEasyDrawMotion(model, normal, (int)(frame % normal->frames));
        } else {
            result_light(0.5F, 0.5F);
            njCnkEasyDrawObject(model);
        }
        i++;
    }
    njPopMatrix(1);
    njSetMatrix(0, MATRIX_ARG(saved));
    init_game_screen(&screen, 500, 320, 240);
    njSetScreen(&screen);
}

void draw_result_record(StageResults *results)
{
    RenderScreen screen;
    View view;
    float saved[4][4];
    Vec3 position;
    Model *model = result_record_model;
    KeyMotion *motion = result_record_motion;
    float scale;

    position = record_origin;
    scale = 0.030000001F;
    init_game_screen(&screen, 500, 320, 240);
    njSetScreen(&screen);
    njGetMatrix(MATRIX_ARG(saved));
    njInitView(&view);
    njSetView(&view);
    njControl3D(0);
    result_light(1 / scale, 0.5F / scale);
    njPushMatrixEx();
    njTranslate(0, position.x, position.y, position.z);
    njScale(0, scale, scale, scale);
#ifdef NONMATCHING
    {
        int frame = port_is_midpoint() ? results->record_frame
                                       : ++results->record_frame;
        if ((unsigned)frame < motion->frames) {
            njCnkEasyDrawMotion(model, motion, frame);
        } else {
            njCnkEasyDrawObject(model);
        }
    }
#else
    if ((unsigned)++results->record_frame < motion->frames) {
        njCnkEasyDrawMotion(model, motion, results->record_frame);
    } else {
        njCnkEasyDrawObject(model);
    }
#endif
    njPopMatrixEx();
    njSetMatrix(0, MATRIX_ARG(saved));
    init_game_screen(&screen, 500, 320, 240);
    njSetScreen(&screen);
}
