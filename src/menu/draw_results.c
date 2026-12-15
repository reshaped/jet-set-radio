#include "text/menu.h"
#include "runtime.h"
#include "game.h"
#include "draw/ninja_state.h"
#include "menu/results.h"
#include "hud/trick_display.h"
#include "motion/motion.h"
#include "text/text.h"

/* CodeWarrior optimizes this file for speed, not size */
#ifdef __MWERKS__
#pragma optimize_for_size off
#endif

static inline int result_flag(unsigned layout, int index)
{
    return layout_flags[layout][index];
}

static inline void draw_result_line(int y, char *text)
{
    draw_text((640.0F - plain_full_width(text)) / 2.0F, y, -0.2F, text,
              0xffe6e600);
}

static inline unsigned title_delay(KeyMotion *motion)
{
    return motion->frames * 3;
}

void draw_results_task(StageResults *results)
{
    Vec3 ranks;
    Vec3 title;
    char text[256];
    char number[16];
    int y, layout;

    ranks = rank_origin;
    title = title_origin;
    if (stage_group() == STAGE_FINAL) {
        return;
    }
    njControl3D(0);
    switch (results->state) {
    case RESULT_FADE_OUT:
    case RESULT_LEAVE:
    case RESULT_HOLD:
        if (results->new_record) {
            draw_result_record(results);
        }
        /* fall through */
    case RESULT_TALLY:
    case RESULT_SHOW_TIME:
    /* nothing sets the states 16, 17 and 20 */
    case 16:
    case 17:
    case 20:
        results->motion_frame++;
        y = 200;
        if (result_flag(results->layout, RESULT_TAGS) &&
            results->graffiti > 0) {
            format_fullwidth(results->graffiti, number);
            sprintf(text, game_menu_text[1], number);
            draw_result_line(y, text);
            if (result_flag(results->layout, RESULT_SCORE)) {
                y = 168;
                title.y = 0.08F;
            }
        }
        if (result_flag(results->layout, RESULT_SCORE)) {
            format_fullwidth(results->displayed, number);
            sprintf(text, game_menu_text[0], number);
            draw_result_line(y, text);
        }
        layout = results->layout;
        if (result_flag(layout, RESULT_TITLE)) {
            unsigned frame = results->motion_frame;
            unsigned duration = title_delay(*rank_motions[0]);
            if (frame >= duration) {
                draw_result_title(layout, frame - duration, title, 0.025F);
            }
        }
        if (result_flag(results->layout, RESULT_RANK)) {
            draw_result_ranks(results->rank, results->motion_frame, ranks,
                              0.025F);
        }
        if (result_flag(results->layout, RESULT_CHARACTER) &&
            result_character() > 0) {
            sprintf(text, game_menu_text[2],
                    select_names[language][result_character()]);
            draw_result_line(200, text);
        }
        if (result_flag(results->layout, RESULT_TIME)) {
            draw_text(200, 200, -0.2F, game_menu_text[3], 0xffe6e600);
        }
        break;
    case RESULT_COUNT_HEALTH:
        break;
    }
}
