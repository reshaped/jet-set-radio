#include <assert.h>
#include <string.h>
#include "menu/records_menu.h"
#include "menu/menu_render.h"
#include "save/models.h"

void draw_records_menu(RecordsMenu *menu);

GameSettings game_settings;
Model **result_intro[1], **result_frame[1], **result_labels_short[1],
    **result_labels_full[1];
Model **result_headings[1], **result_cells[1];
Motion **result_intro_motions[1], **result_frame_motions[1],
    **result_label_motions[1];
Motion **result_heading_motions[1], **result_cell_motions[1];
int result_top_rows[] = {0, 0, 1, 2, 2};

static Model arrows[2];
static Motion motions[] = {{0, 5, 0}, {0, 7, 0}};
Model *result_arrow_up = arrows, *result_arrow_down = arrows + 1;
Motion *result_arrow_up_motion = motions,
       *result_arrow_down_motion = motions + 1;

static RecordsMenu menu;
static int depth, intro_done, row, start;
static char trace[48];
static unsigned events;

static void event(char code)
{
    assert(events + 1 < sizeof(trace));
    trace[events++] = code;
    trace[events] = 0;
}

void njSetScreen(RenderScreen *s)
{
    assert(!depth && s->dist == 450 && s->w == 640 && s->h == 480);
    assert(s->cx == 320 && s->cy == 240);
    event('S');
}
void njGetMatrix(float m[4][4])
{
    m[2][3] = 12.5F;
    event('G');
}
void njSetMatrix(float m[4][4], float saved[4][4])
{
    assert(!m && saved[2][3] == 12.5F);
    event('M');
}
void njInitView(View *v)
{
    v->roll = 123;
    event('I');
}
void njSetView(View *v)
{
    assert(v->roll == 123);
    event('V');
}
void njControl3D(unsigned flags)
{
    assert(!flags);
    event('C');
}
void njCnkSetEasyLight(float x, float y, float z)
{
    assert(x == 1 && y == 1 && z == 1);
    event('L');
}
void njCnkSetEasyLightIntensity(float i, float a)
{
    assert(i == 1 && a == 0.5F);
    event('A');
}
void njCnkSetEasyLightColor(float r, float g, float b)
{
    assert(r == 1 && g == 1 && b == 1);
    event('B');
}
int njPushMatrix(float (*m)[16])
{
    assert(!m && depth == 0);
    ++depth;
    event('(');
    return 1;
}
int njPopMatrix(unsigned count)
{
    assert(count == 1 && depth == 1);
    --depth;
    event(')');
    return 1;
}
int njPushMatrixEx(void)
{
    assert(depth == 1);
    ++depth;
    event('[');
    return 1;
}
int njPopMatrixEx(void)
{
    assert(depth == 2);
    --depth;
    event(']');
    return 1;
}

void translate(float x, float y, float z)
{
    if (depth == 1) {
        assert(x == 3 && y == -4 && z == 8);
    } else {
        assert(depth == 2 && x == 0 && y == menu.scroll && z == 0);
    }
    event('T');
}
void scale_matrix(float x, float y, float z)
{
    assert(x == 0.75F && y == x && z == x);
    event('X');
}

int animate_once(Model ***objects, Motion ***tracks, float frame)
{
    assert(objects == result_intro && tracks == result_intro_motions &&
           frame == menu.frame);
    event('i');
    return intro_done;
}
int animate_loop(Model ***objects, Motion ***tracks, float frame)
{
    assert(objects == result_frame && tracks == result_frame_motions &&
           frame == menu.frame);
    event('f');
    return 0;
}
int animate_raised(Model ***objects, Motion ***tracks, float frame,
                   int selected)
{
    assert(frame == menu.frame);
    if (objects == result_headings) {
        assert(tracks == result_heading_motions && selected == row &&
               depth == 2);
        event('h');
    } else if (objects == result_cells) {
        assert(tracks == result_cell_motions && selected == menu.selection &&
               depth == 2);
        event('c');
    } else {
        int brief = menu.selection == 0 || menu.selection == 4;
        assert(objects == (brief ? result_labels_short : result_labels_full));
        assert(tracks == result_label_motions && selected == row && depth == 1);
        event('l');
    }
    return 0;
}
int animate_range(Model ***objects, Motion ***tracks, float frame, int selected,
                  int first, int count)
{
    assert(frame == menu.frame);
    if (objects == result_headings) {
        assert(tracks == result_heading_motions && selected == row &&
               first == start && count == 3);
        event('H');
    } else {
        assert(objects == result_cells && tracks == result_cell_motions &&
               selected == menu.selection);
        assert(first == start * 4 && count == 12);
        event('K');
    }
    return 0;
}
int draw_motion(Model *model, Motion *motion, float frame, int mode)
{
    /* both arrows draw at the integer part of menu.frame modulo 5. that is
     * the up motion's frame count, not the down motion's 7 */
    assert(depth == 1 && frame == 2 && mode == 1);
    if (model == result_arrow_up) {
        assert(motion == result_arrow_up_motion);
        event('u');
    } else {
        assert(model == result_arrow_down &&
               motion == result_arrow_down_motion);
        event('d');
    }
    return 0;
}
void draw_record_scores(RecordsMenu *m)
{
    assert(m == &menu && depth == 1);
    event('R');
}

static void check(unsigned state, int selection, int unlock, const char *body)
{
    char expected[48] = "SGIVCLAB(TX";
    memset(&menu, 0, sizeof(menu));
    game_settings.progress[3] = unlock == 1;
    game_settings.story_clear_count = unlock == 2;
    menu.state = state;
    menu.selection = selection;
    menu.position.x = 3;
    menu.position.y = -4;
    menu.position.z = 8;
    menu.scale = 0.75F;
    menu.scroll = -11.6F;
    menu.frame = 12.75F;
    row = selection / 4;
    start = unlock ? result_top_rows[row] : 0;
    events = 0;
    draw_records_menu(&menu);
    assert(menu.frame == 13.75F && menu.selection == selection);
    if ((state == RECORDS_START || state == RECORDS_INTRO) && intro_done == 1) {
        state = RECORDS_SELECT;
    }
    assert(menu.state == state);
    strcat(expected, body);
    strcat(expected, ")MS");
    assert(!strcmp(trace, expected) && depth == 0);
}

int main(void)
{
    check(RECORDS_START, 0, 0, "i");
    intro_done = 2;
    check(RECORDS_INTRO, 0, 0, "i");
    intro_done = 1;
    check(RECORDS_INTRO, 0, 0, "i");
    check(RECORDS_SELECT, 0, 0, "flHKR");
    check(RECORDS_SELECT, 11, 0, "flHKR");
    check(RECORDS_SELECT, 4, 1, "fl[THK]dR");
    check(RECORDS_SELECT, 9, 2, "fl[THK]udR");
    check(RECORDS_SELECT, 19, 1, "fl[THK]uR");
    check(RECORDS_UP, 3, 1, "fl[Thc]dR");
    check(RECORDS_DOWN, 11, 1, "fl[Thc]udR");
    check(RECORDS_DOWN, 13, 2, "fl[Thc]uR");
    check(RECORDS_EXIT, 0, 1, "");
    return 0;
}
