#include "game.h"
#include "text/menu.h"
#include "runtime.h"
#include "task/stack.h"
#include "system/member_offset.h"
#include "menu/records_menu.h"
#include "menu/records_layout.h"
#include "text/text.h"
#include "hud/digits.h"

#define RANK_COLOR 0xff00a2ff
#define SCORE_COLOR 0xfff0f000
enum { RECORD_TEXT_BYTES = 50 };
/* a RECORD_STORY row's value right-aligns in ALTERNATE_VALUE_WIDTH. the
 * units p, t and s follow a score at 0, UNIT_T_OFFSET and UNIT_S_OFFSET.
 * together they take UNITS_WIDTH */
#define ALTERNATE_VALUE_WIDTH 134
#define UNIT_T_OFFSET 12
#define UNIT_S_OFFSET 24
#define UNITS_WIDTH 36

#ifdef __MWERKS__
#pragma opt_common_subs off
#pragma opt_loop_invariants off

#define PAGE_OFFSET(s) ((((s) << 2) + (unsigned)(s)) * 8)
#define MAP_LABEL(table, index, base)                                          \
    (((const char **)((char *)(table) + ((index) << 2)))[base])
#define RANK_AT(type, table, offset) (*(type *)((unsigned)(table) + (offset)))
#define ROW_AT(table, field, offset)                                           \
    (*(const float *)((const char *)&(table)[0].field + (offset)))
#define SCALE_AT(field, offset) ROW_AT(ranking_text_scales, field, offset)
#define RECORD_ICON(index, offset)                                             \
    (*(signed char *)((unsigned)&game_settings.records[0][0].skater +          \
                      PAGE_OFFSET(index) + (offset)))
#define LAP_SCORE(index, offset)                                               \
    (*(unsigned *)((char *)&game_settings.records + PAGE_OFFSET(index) +       \
                   (offset)))

/* RecordPrint is sprintf called with only the buffer in R4, after the caller
 * has pushed the other arguments. above the pushes, draw_record_scores's
 * frame holds RECORD_LOCALS bytes, then its digits array, then its text
 * array */
typedef int (*RecordPrint)(char *);
enum { RECORD_LOCALS = 3 * sizeof(int) };

static inline RecordPrint record_printer(void)
{
    register RecordPrint call;
    /* clang-format off */
    asm {
        .set noreorder
        MOV.L sprintf, call
        .set reorder
    }
    /* clang-format on */
    return call;
}

static inline char *score_text_buffer(void)
{
    register unsigned address;
    /* clang-format off */
    asm { MOV R15, address }
    /* clang-format on */
    return (char *)(address +
                    (RECORD_LOCALS + 2 * sizeof(int) + RECORD_TEXT_BYTES));
}

static inline char *lap_decimal_point(register int offset)
{
    register unsigned sp;
    register int out;
    /* clang-format off */
    asm {
        MOV R15, sp
        MOV offset, out
    }
    /* clang-format on */
    sp += RECORD_LOCALS + sizeof(int);
    out += sp;
    return (char *)out;
}

/* pop_argument_pair for any count. its restore of R15 leaves out
 * .set noreorder. CodeWarrior may then move it into the next branch's delay
 * slot, as in the image */
static inline void pop_arguments(int arguments)
{
    register int *sp;
    /* clang-format off */
    asm { MOV R15, sp }
    /* clang-format on */
    sp += arguments;
    /* clang-format off */
    asm { MOV sp, R15 }
    /* clang-format on */
}

#define WRITE_VALUE(text, format, digits, finish)                              \
    do {                                                                       \
        push_int_argument((int)(digits));                                      \
        push_int_argument((int)(format));                                      \
        {                                                                      \
            RecordPrint print = record_printer();                              \
            print(score_text_buffer());                                        \
        }                                                                      \
        finish;                                                                \
    } while (0)

#define WRITE_POINT(digits, index, separator, finish)                          \
    do {                                                                       \
        push_int_argument((int)(separator));                                   \
        {                                                                      \
            char *point = lap_decimal_point(index);                            \
            record_printer()(point);                                           \
        }                                                                      \
        finish;                                                                \
    } while (0)
#define WRITE_DASH(text) sprintf(text, result_text.dash)
#else
#include <string.h>
#define MAP_LABEL(table, index, base) ((table)[(index) + (base)])
#define RANK_AT(type, table, offset) ((table)[(offset) / 4])
#define ROW_AT(table, field, offset)                                           \
    ((table)[(offset) / sizeof(RecordPoint)].field)
#define SCALE_AT(field, offset)                                                \
    (ranking_text_scales[(offset) / sizeof(TextScale)].field)
#define WRITE_VALUE(text, format, digits, finish) sprintf(text, format, digits)
#define WRITE_DASH(text) strcpy(text, result_text.dash)

/* write hundredths as a lap time. whole seconds sit right-aligned in four
 * fullwidth columns, blank when 0, and two fullwidth decimals follow the
 * point */
static void format_lap(unsigned hundredths, char *digits)
{
    unsigned seconds = hundredths / 100;
    unsigned place;
    for (place = 1000; place && seconds < place; place /= 10) {
        *digits++ = ' ';
        *digits++ = ' ';
    }
    if (seconds) {
        format_fullwidth(seconds, digits);
        digits += strlen(digits);
    }
#ifdef JGR_JP
    if (language == LANGUAGE_JAPANESE) {
        *digits++ = result_text.fullwidth_dot[0];
        *digits++ = result_text.fullwidth_dot[1];
    } else
#endif
    {
        *digits++ = result_text.dot[0];
    }
    format_fullwidth(hundredths / 10 % 10, digits);
    format_fullwidth(hundredths % 10, digits + 2);
}
#endif

#ifdef JGR_JP
static inline const char **record_name_labels(void)
{
#ifdef __MWERKS__
    /* the image loads map_text's address through R0, and the asm makes
     * CodeWarrior do the same */
    register const char ***labels;
    /* clang-format off */
    asm {
        MOV.L map_text, R0
        MOV R0, labels
    }
    /* clang-format on */
    return *labels;
#else
    return map_text;
#endif
}

void draw_stretched_record_text(int x, int y, float depth, const char *text,
                                unsigned color, float sx, float sy)
{
    draw_font_text(x, y, depth, text, color, sx, sy);
    draw_font_text(x + 1, y + 1, RECORD_SHADOW_DEPTH, text, RECORD_SHADOW_COLOR,
                   sx, sy);
}
#endif

void draw_record_scores(RecordsMenu *menu)
{
    char text[RECORD_TEXT_BYTES], digits[RECORD_TEXT_BYTES];
    int i, count, width, score;
    signed char record_rank;
    int mission, page, kind;
    /* the current row's byte offsets into its tables. row_offset steps a
     * ScoreEntry and a RecordPoint alike, both 8 bytes, and scale_offset steps
     * a TextScale. rank_offset steps the 4 bytes of an SH-4 pointer or int */
    int row_offset, scale_offset, rank_offset;
    const char *title;
#ifdef __MWERKS__
    int j;
    float lap;
#endif
    unsigned rank_color = RANK_COLOR, score_color = SCORE_COLOR;
    unsigned progress_offset = MEMBER_OFFSET(GameSettings, progress);

#ifndef __MWERKS__
    if ((unsigned)menu->selection >= RECORD_PAGES) {
        return;
    }
#endif
#ifdef JGR_JP
    if (language == LANGUAGE_JAPANESE) {
        set_text_font(1);
        draw_stretched_record_text(
            120, 88, -0.2F,
            MAP_LABEL(map_text, RECORD_DISTRICT(menu->selection), 58),
            rank_color, 0.46F, 0.85F);
        set_text_font(0);
    } else {
        set_text_font(0);
        draw_record_text(
            120, 90, -0.2F,
            MAP_LABEL(map_text, RECORD_DISTRICT(menu->selection), 58),
            rank_color, 0.8F);
    }
#else
    set_text_font(0);
    {
        const char ***labels = &map_text;
        draw_record_text(
            120, 90, -0.2F,
            MAP_LABEL(*labels, RECORD_DISTRICT(menu->selection), 58),
            rank_color, 0.8F);
    }
#endif
    format_fullwidth(game_settings.completion[RECORD_DISTRICT(menu->selection)],
                     digits);
    WRITE_VALUE(text, result_text.format, digits, pop_argument_pair());
    width = full_text_width(text, 0.8F);
    draw_record_text(310 - width, 90, -0.2F, text, rank_color, 0.8F);

    if (menu->selection == STORY_PAGE(DISTRICT_SHIBUYA) ||
        menu->selection == STORY_PAGE(DISTRICT_KOGANE)) {
        count = 4;
    } else {
        count = 5;
    }

    i = 0;
    if (count <= 0) {
        return;
    }
    row_offset = i;
#ifdef JGR_JP
    scale_offset = 0;
#else
    scale_offset = i * sizeof(TextScale);
#endif
    rank_offset = i;
    do {
        page = menu->selection;
#ifdef __MWERKS__
        {
            unsigned offset = PAGE_OFFSET(page);
            score =
                *(int *)((char *)&game_settings.records + offset + row_offset);
            record_rank =
                *(signed char *)((char *)&game_settings.records[0][0].rank +
                                 offset + row_offset);
        }
#else
        score = game_settings.records[page][i].score;
        record_rank = (signed char)game_settings.records[page][i].rank;
#endif
        set_text_font(1);
#ifdef __MWERKS__
        if (score) {
#else
        if (score && (unsigned)record_rank < RECORD_RANKS) {
#endif
#ifdef JGR_JP
            if (language == LANGUAGE_JAPANESE) {
                if (RECORD_KIND(menu->selection) == RECORD_STORY) {
                    draw_stretched_record_text(
                        alternate_name_offset.x +
                            ROW_AT(alternate_rows, x, row_offset),
                        ROW_AT(alternate_rows, y, row_offset) +
                            alternate_name_offset.y,
                        -0.2F, MAP_LABEL(map_text, record_rank, 52),
                        result_colors[record_rank],
                        alternate_text_scale.name * 0.5F,
                        alternate_text_scale.name);
                } else {
                    float sy = SCALE_AT(name, scale_offset);
                    float sx = sy * 0.5F;
                    unsigned color = result_colors[record_rank];
                    draw_stretched_record_text(
                        ROW_AT(ranking_rows, x, row_offset) +
                            ROW_AT(ranking_name_offsets, x, row_offset),
                        ROW_AT(ranking_rows, y, row_offset) +
                            ROW_AT(ranking_name_offsets, y, row_offset),
                        -0.2F, MAP_LABEL(record_name_labels(), record_rank, 52),
                        color, sx, sy);
                }
            } else
#endif
            {
                if (RECORD_KIND(menu->selection) == RECORD_STORY) {
                    draw_record_text(
                        alternate_name_offset.x +
                            ROW_AT(alternate_rows, x, row_offset),
                        ROW_AT(alternate_rows, y, row_offset) +
                            alternate_name_offset.y,
                        -0.2F, MAP_LABEL(map_text, record_rank, 52),
                        result_colors[record_rank], alternate_text_scale.name);
                } else {
                    draw_record_text(
                        ROW_AT(ranking_rows, x, row_offset) +
                            ROW_AT(ranking_name_offsets, x, row_offset),
                        ROW_AT(ranking_rows, y, row_offset) +
                            ROW_AT(ranking_name_offsets, y, row_offset),
                        -0.2F, MAP_LABEL(map_text, record_rank, 52),
                        result_colors[record_rank],
                        SCALE_AT(name, scale_offset));
                }
            }
            page = menu->selection;
#ifdef __MWERKS__
            draw_record_icon(RECORD_ICON(page, row_offset), i);
#else
            if (game_settings.records[page][i].skater < RECORD_ICON_COUNT) {
                draw_record_icon(game_settings.records[page][i].skater, i);
            }
#endif
        }
        set_text_font(0);
        page = menu->selection;
        if (RECORD_KIND(page) == RECORD_STORY) {
            switch (page) {
#ifndef __MWERKS__
            default:
                return;
#endif
            case STORY_PAGE(DISTRICT_SHIBUYA):
            case STORY_PAGE(DISTRICT_KOGANE):
            case STORY_PAGE(DISTRICT_BENTEN):
                /* PROGRESS_SHIBUYA_1, PROGRESS_KOGANE_1 and PROGRESS_BENTEN_1
                 * are each one past their district's story page */
                mission = page + i + 1;
                break;
            case STORY_PAGE(DISTRICT_BANTAM):
                mission = PROGRESS_BANTAM;
                break;
            case STORY_PAGE(DISTRICT_GRIND_SQUARE):
                mission = PROGRESS_GRIND_SQUARE;
                break;
            }

            if ((progress_offset + (unsigned char *)&game_settings)[mission] ==
                    MISSION_CLEARED ||
                game_settings.story_clear_count) {
                if (page == STORY_PAGE(DISTRICT_BANTAM)) {
                    title = map_text[63];
                    if (i > 0) {
                        break;
                    }
                } else if (page == STORY_PAGE(DISTRICT_GRIND_SQUARE)) {
                    title = map_text[64];
                    if (i > 0) {
                        break;
                    }
                } else {
                    title = map_text[page + 8 + i];
                }
#ifdef JGR_JP
                if (language == LANGUAGE_JAPANESE) {
                    float sy = alternate_text_scale.rank;
                    float sx = sy * 0.5F;
                    set_text_font(1);
                    draw_stretched_record_text(
                        ROW_AT(alternate_rows, x, row_offset),
                        ROW_AT(alternate_rows, y, row_offset), -0.2F, title,
                        rank_color, sx, sy);
                    set_text_font(0);
                } else
#endif
                {
                    draw_record_text(ROW_AT(alternate_rows, x, row_offset),
                                     ROW_AT(alternate_rows, y, row_offset),
                                     -0.2F, title, rank_color,
                                     alternate_text_scale.rank);
                }
            }
        } else {
            draw_record_text(ROW_AT(ranking_rows, x, row_offset),
                             ROW_AT(ranking_rows, y, row_offset), -0.2F,
                             RANK_AT(char *, result_ranks, rank_offset),
                             rank_color, SCALE_AT(rank, scale_offset));
        }

        page = menu->selection;
        if (RECORD_KIND(page) == RECORD_CRUSH) {
#ifdef __MWERKS__
            unsigned raw = LAP_SCORE(page, row_offset);
            lap = raw;
            if ((float)raw == 0) {
                WRITE_DASH(text);
            } else {
                /* lap starts in thousands of seconds, so the first column
                 * holds the thousands digit. columns stay blank until lap
                 * reaches 1, decimals included. a one-byte point moves the
                 * decimals back a byte */
                lap /= 100000.0F;
                j = 0;
                if (j < 13) {
                    do {
                        if (j == 8) {
#ifdef JGR_JP
                            if (language == LANGUAGE_JAPANESE) {
                                WRITE_POINT(digits, j,
                                            result_text.fullwidth_dot,
                                            pop_arguments(1));
                            } else
#endif
                            {
                                WRITE_POINT(digits, j, result_text.dot,
                                            pop_argument());
                                --j;
                            }
                        } else {
                            if (lap >= 1) {
                                format_fullwidth((int)lap % 10, digits + j);
                            } else {
                                digits[j] = ' ';
                                digits[j + 1] = ' ';
                            }
                            lap *= 10.0F;
                        }
                        j += 2;
                    } while (j < 13);
                }
#else
            if (score <= 0) {
                WRITE_DASH(text);
            } else {
                format_lap(score, digits);
#endif
                WRITE_VALUE(text, result_text.lap, digits, pop_arguments(2));
            }
        } else {
            format_fullwidth(score, digits);
            WRITE_VALUE(text, result_text.format, digits, pop_argument_pair());
        }

        kind = RECORD_KIND(menu->selection);
        if (kind == RECORD_STORY) {
            width = full_text_width(digits, alternate_text_scale.value);
            draw_record_text(alternate_value_offset.x +
                                 ROW_AT(alternate_rows, x, row_offset) +
                                 ALTERNATE_VALUE_WIDTH - width,
                             ROW_AT(alternate_rows, y, row_offset) +
                                 alternate_value_offset.y,
                             -0.2F, text, score_color,
                             alternate_text_scale.value);
            draw_record_text(alternate_units_offset.x +
                                 ROW_AT(alternate_rows, x, row_offset),
                             ROW_AT(alternate_rows, y, row_offset) +
                                 alternate_units_offset.y,
                             -0.2F, result_text.p, score_color,
                             alternate_text_scale.units);
            draw_record_text(
                alternate_units_offset.x +
                    ROW_AT(alternate_rows, x, row_offset) + UNIT_T_OFFSET,
                ROW_AT(alternate_rows, y, row_offset) +
                    alternate_units_offset.y,
                -0.2F, result_text.t, score_color, alternate_text_scale.units);
            draw_record_text(
                alternate_units_offset.x +
                    ROW_AT(alternate_rows, x, row_offset) + UNIT_S_OFFSET,
                ROW_AT(alternate_rows, y, row_offset) +
                    alternate_units_offset.y,
                -0.2F, result_text.s, score_color, alternate_text_scale.units);
        } else if (kind == RECORD_CRUSH) {
            /* a time has no units, so it ends where they would */
            width = full_text_width(text, SCALE_AT(value, scale_offset));
            draw_record_text(
                ROW_AT(ranking_rows, x, row_offset) +
                    ROW_AT(ranking_value_offsets, x, row_offset) +
                    RANK_AT(const int, ranking_value_widths, rank_offset) -
                    width + UNITS_WIDTH,
                ROW_AT(ranking_rows, y, row_offset) +
                    ROW_AT(ranking_value_offsets, y, row_offset),
                -0.2F, text, score_color, SCALE_AT(value, scale_offset));
        } else {
            width = full_text_width(digits, SCALE_AT(value, scale_offset));
            draw_record_text(
                ROW_AT(ranking_rows, x, row_offset) +
                    ROW_AT(ranking_value_offsets, x, row_offset) +
                    RANK_AT(const int, ranking_value_widths, rank_offset) -
                    width,
                ROW_AT(ranking_rows, y, row_offset) +
                    ROW_AT(ranking_value_offsets, y, row_offset),
                -0.2F, text, score_color, SCALE_AT(value, scale_offset));
            draw_record_text(ROW_AT(ranking_rows, x, row_offset) +
                                 ROW_AT(ranking_units_offsets, x, row_offset),
                             ROW_AT(ranking_rows, y, row_offset) +
                                 ROW_AT(ranking_units_offsets, y, row_offset),
                             -0.2F, result_text.p, score_color,
                             SCALE_AT(units, scale_offset));
            draw_record_text(ROW_AT(ranking_rows, x, row_offset) +
                                 ROW_AT(ranking_units_offsets, x, row_offset) +
                                 UNIT_T_OFFSET,
                             ROW_AT(ranking_rows, y, row_offset) +
                                 ROW_AT(ranking_units_offsets, y, row_offset),
                             -0.2F, result_text.t, score_color,
                             SCALE_AT(units, scale_offset));
            draw_record_text(ROW_AT(ranking_rows, x, row_offset) +
                                 ROW_AT(ranking_units_offsets, x, row_offset) +
                                 UNIT_S_OFFSET,
                             ROW_AT(ranking_rows, y, row_offset) +
                                 ROW_AT(ranking_units_offsets, y, row_offset),
                             -0.2F, result_text.s, score_color,
                             SCALE_AT(units, scale_offset));
        }
        ++i;
        row_offset += sizeof(RecordPoint);
        scale_offset += sizeof(TextScale);
        rank_offset += 4;
    } while (i < count);
}
