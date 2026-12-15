#include "menu/results.h"
#include "hud/trick_display.h"
#include "motion/motion.h"
#include "text/text.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

Vec3 rank_origin = {1, 2, 3};
Vec3 title_origin = {4, 5, 6};
signed char layout_flags[6][RESULT_FLAG_COUNT];
static KeyMotion key = {NULL, 4, 0, 0}, *motion = &key;
KeyMotion **rank_motions[] = {&motion};
static char *names[] = {"zero", "one", "two"};
char **select_names[] = {NULL, names};
static const char *menu[] = {"Total %s", "Graffiti %s", "Name %s", "Bonus"};
const char **game_menu_text = menu;
int language = 1;

static int group, character, controlled, records, titles, ranks, lines;
static StageResults results;
static int title_frame;
static float title_y;
static char output[4][48];
static int line_y[4];

void njControl3D(unsigned flags)
{
    assert(flags == 0);
    ++controlled;
}
int stage_group(void)
{
    return group;
}
int result_character(void)
{
    return character;
}
int plain_full_width(const char *text)
{
    return (int)strlen(text) * 9;
}
void format_fullwidth(int number, char *text)
{
    sprintf(text, "%d", number);
}
void draw_result_record(StageResults *r)
{
    assert(r == &results);
    ++records;
}

void draw_text(int x, int y, float z, const char *text, unsigned color)
{
    assert(z == -0.2F && color == 0xffe6e600);
    assert(x ==
           (!strcmp(text, "Bonus") ? 200 : (640 - plain_full_width(text)) / 2));
    assert(lines < 4 && strlen(text) < sizeof(output[0]));
    strcpy(output[lines], text);
    line_y[lines++] = y;
}
void draw_result_title(int layout, int frame, Vec3 position, float scale)
{
    assert(layout == results.layout && scale == 0.025F);
    assert(position.x == 4 && position.z == 6);
    title_frame = frame;
    title_y = position.y;
    ++titles;
}
void draw_result_ranks(int rank, unsigned frame, Vec3 position, float scale)
{
    assert(rank == 7 && frame == results.motion_frame && scale == 0.025F);
    assert(position.x == 1 && position.y == 2 && position.z == 3);
    ++ranks;
}

#define SAMPLED_COLUMNS 6

/* each layout draws under all 64 settings of six of its layout_flags. each
 * setting draws at motion frames 4, 5 and 6, and the title first shows at
 * 5 */
static void check_layouts(void)
{
    static const int columns[] = {RESULT_TITLE, RESULT_SCORE,     RESULT_RANK,
                                  RESULT_TAGS,  RESULT_CHARACTER, RESULT_TIME};
    int layout;
    unsigned mask, bit, frame;

    results.state = RESULT_HOLD;
    results.new_record = 1;
    results.graffiti = 7;
    character = 2;
    key.frames = 2;
    for (layout = 0; layout < 6; ++layout) {
        results.layout = layout;
        memset(layout_flags, 0, sizeof(layout_flags));
        for (mask = 0; mask < 64; ++mask) {
            int title = !!(mask & 1);
            int total = !!(mask & 2);
            int rank = !!(mask & 4);
            int graffiti = !!(mask & 8);
            int name = !!(mask & 16);
            int bonus = !!(mask & 32);
            const char *expected[] = {
                graffiti ? "Graffiti 7" : NULL, total ? "Total 321" : NULL,
                name ? "Name two" : NULL, bonus ? "Bonus" : NULL};
            for (bit = 0; bit < SAMPLED_COLUMNS; ++bit) {
                layout_flags[layout][columns[bit]] =
                    mask & (1U << bit) ? -1 : 0;
            }
            for (frame = 4; frame <= 6; ++frame) {
                int i, line = 0;
                results.motion_frame = frame;
                titles = ranks = records = lines = 0;
                draw_results_task(&results);
                assert(results.motion_frame == frame + 1 && records == 1);
                assert(titles == (title && frame >= 5));
                assert(ranks == rank);
                assert(lines == total + graffiti + name + bonus);
                for (i = 0; i < 4; ++i) {
                    if (expected[i]) {
                        assert(!strcmp(output[line], expected[i]));
                        ++line;
                    }
                }
                if (titles) {
                    assert(title_frame == (int)frame - 5);
                    assert(title_y ==
                           (total && graffiti ? 0.08F : title_origin.y));
                }
            }
        }
    }
}

int main(void)
{
    static const int states[] = {
        RESULT_TALLY, RESULT_SHOW_TIME, RESULT_FADE_OUT, RESULT_LEAVE, 16, 17,
        20,           RESULT_HOLD};
    unsigned i;
    results.state = RESULT_FADE_OUT;
    results.layout = LAYOUT_GRAFFITI;
    results.rank = 7;
    results.displayed = 321;
    results.graffiti = 42;
    results.motion_frame = 10;
    results.new_record = 1;
    group = STAGE_FINAL;
    draw_results_task(&results);
    assert(!controlled && !records && results.motion_frame == 10);
    group = STAGE_SHIBUYA;
    results.state = RESULT_COUNT_HEALTH;
    draw_results_task(&results);
    assert(controlled == 1 && results.motion_frame == 10 && !records);
    results.state = RESULT_FADE_OUT;
    memset(layout_flags[LAYOUT_GRAFFITI], 1,
           sizeof(layout_flags[LAYOUT_GRAFFITI]));
    character = 2;
    draw_results_task(&results);
    assert(results.motion_frame == 11 && !titles && ranks == 1 && records == 1);
    assert(lines == 4 && !strcmp(output[0], "Graffiti 42") && line_y[0] == 200);
    assert(!strcmp(output[1], "Total 321") && line_y[1] == 168);
    assert(!strcmp(output[2], "Name two") && line_y[2] == 200);
    assert(!strcmp(output[3], "Bonus") && line_y[3] == 200);

    lines = 0;
    character = 0;
    results.new_record = 0;
    draw_results_task(&results);
    assert(results.motion_frame == 12 && titles == 1 && title_frame == 0);
    assert(title_y == 0.08F && title_origin.y == 5);
    assert(lines == 3 && ranks == 2 && records == 1);
    results.graffiti = 0;
    lines = 0;
    draw_results_task(&results);
    assert(results.motion_frame == 13 && titles == 2 && title_frame == 1);
    assert(lines == 2 && line_y[0] == 200 && title_y == 5);

    memset(layout_flags, 0, sizeof(layout_flags));
    lines = records = ranks = titles = 0;
    results.new_record = 1;
    for (i = 0; i < sizeof(states) / sizeof(states[0]); ++i) {
        int previous = records;
        results.state = states[i];
        draw_results_task(&results);
        assert(records - previous ==
               (states[i] == RESULT_FADE_OUT || states[i] == RESULT_LEAVE ||
                states[i] == RESULT_HOLD));
    }
    assert(records == 3 && !lines && !ranks && !titles &&
           results.motion_frame == 21);
    /* the rank alone draws while the motion frame wraps from ~0U to 0 */
    results.new_record = 0;
    results.motion_frame = ~0U;
    layout_flags[LAYOUT_GRAFFITI][RESULT_RANK] = -1;
    draw_results_task(&results);
    assert(results.motion_frame == 0 && !titles && ranks == 1 && !lines);
    layout_flags[LAYOUT_GRAFFITI][RESULT_RANK] = 0;
    layout_flags[LAYOUT_GRAFFITI][RESULT_TITLE] = 1;
    key.frames = 2;
    results.motion_frame = 8;
    draw_results_task(&results);
    assert(titles == 1 && title_frame == 3 && title_y == title_origin.y);
    assert(ranks == 1 && !lines);
    check_layouts();
    return 0;
}
