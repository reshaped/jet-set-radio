#include <assert.h>
#include <string.h>

#include "menu/records_layout.h"
#include "menu/records_menu.h"

GameSettings game_settings;
unsigned char option_buffer[0x260];
Model *menu_left, *menu_right;
static const char *labels[65];
const char **map_text = labels;

typedef struct {
    int x, y, font;
    unsigned color;
    float scale;
    char label[48];
} Draw;

static Draw calls[40];
static int drawn, font, icons[5], icon_count, widths;
static RecordsMenu menu;

void set_text_font(int id)
{
    font = id;
}

int full_text_width(const char *text, float scale)
{
    assert(scale > 0.0F);
    ++widths;
    return 5 * (int)strlen(text);
}

void draw_record_icon(int character, int i)
{
    assert(i >= 0 && i < 5 && font == 1);
    assert(!icons[i]);
    icons[i] = character;
    ++icon_count;
}

void draw_record_text(int x, int y, float depth, const char *text,
                      unsigned color, float scale)
{
    Draw *call;
    assert(drawn < 40 && depth == -0.2F &&
           strlen(text) < sizeof(calls[0].label));
    call = &calls[drawn++];
    call->x = x;
    call->y = y;
    call->font = font;
    call->color = color;
    call->scale = scale;
    strcpy(call->label, text);
}

static void draw(int selection)
{
    int i;
    memset(icons, 0, sizeof(icons));
    drawn = widths = icon_count = 0;
    menu.selection = selection;
    draw_record_scores(&menu);
    assert(font == 0);
    assert(!strcmp(calls[0].label, labels[58 + selection / 4]));
    assert(calls[0].x == 120 && calls[0].y == 90 &&
           calls[0].color == 0xff00a2ff);
    assert(calls[0].font == 0 && calls[0].scale == 0.8F);
    assert(calls[1].x == 300 && calls[1].y == 90);
    assert((unsigned char)calls[1].label[0] == 0x82);
    assert(calls[1].label[1] == 0x50 + selection / 4);
    for (i = 0; i < drawn; ++i) {
        assert(calls[i].scale > 0.0F);
    }
}

static void points(int selection)
{
    int alternate = selection % 4 == 0;
    int n = selection == 0 || selection == 4 ? 4 : 5;
    int i;
    draw(selection);
    assert(widths == 1 + n && icon_count == 0);
    assert(drawn == 2 + n * (alternate ? 4 : 5));
    for (i = 0; i < n; ++i) {
        Draw *row = calls + 2 + i * (alternate ? 4 : 5);
        Draw *value = row + !alternate;
        if (!alternate) {
            assert(!strcmp(row->label, result_ranks[i]));
        }
        assert(!strcmp(value->label, "\x82\x4f") && value->color == 0xfff0f000);
        assert(!strcmp(value[1].label, result_text.p));
        assert(!strcmp(value[2].label, result_text.t));
        assert(!strcmp(value[3].label, result_text.s));
        assert(value[2].x == value[1].x + 12 && value[3].x == value[1].x + 24);
    }
}

int main(void)
{
    int i;
    char names[65][2];
    for (i = 0; i < 65; ++i) {
        names[i][0] = '!' + i;
        names[i][1] = 0;
        labels[i] = names[i];
    }
    for (i = 0; i < 5; ++i) {
        game_settings.completion[i] = i + 1;
    }
    for (i = 0; i < 20; ++i) {
        if (i % 4 == 1) {
            draw(i);
            assert(drawn == 12 && widths == 6 && icon_count == 0);
            assert(!strcmp(calls[2].label, result_ranks[0]));
            assert(!strcmp(calls[3].label, result_text.dash));
        } else {
            points(i);
        }
    }

    game_settings.records[1][0] = (ScoreEntry){125000, 2, 8};
    game_settings.records[1][4] = (ScoreEntry){25, 5, 10};
    draw(1);
    assert(drawn == 14 && icon_count == 2 && icons[0] == 8 && icons[4] == 10);
    assert(!strcmp(calls[2].label, labels[54]) && calls[2].font == 1);
    assert(calls[2].color == result_colors[2] && calls[2].x == 281 &&
           calls[2].y == 124);
    assert(!strcmp(calls[4].label, "\x82\x6b\x82\x60\x82\x6f\x82\x50\x82\x51"
                                   "\x82\x54\x82\x4f.\x82\x4f\x82\x4f"));
    assert(calls[4].x == 231 && calls[4].y == 148 && calls[4].scale == 1.0F);
    assert(!strcmp(calls[13].label,
                   "\x82\x6b\x82\x60\x82\x6f        .\x82\x51\x82\x54"));

    game_settings.records[1][0] = (ScoreEntry){1, 1, 15};
    game_settings.records[1][4] = (ScoreEntry){-1, 255, 255};
    draw(1);
    assert(icon_count == 0 && drawn == 13);
    assert(!strcmp(calls[4].label,
                   "\x82\x6b\x82\x60\x82\x6f        .\x82\x4f\x82\x50"));
    assert(!strcmp(calls[12].label, result_text.dash));

    drawn = 0;
    menu.selection = -1;
    draw_record_scores(&menu);
    menu.selection = RECORD_PAGES;
    draw_record_scores(&menu);
    assert(!drawn);

    game_settings.progress[1] = 1;
    game_settings.progress[2] = 2;
    game_settings.records[0][0] = (ScoreEntry){321, 3, 11};
    draw(0);
    assert(drawn == 20 && icons[0] == 11 && calls[2].color == result_colors[3]);
    assert(!strcmp(calls[3].label, labels[8]));
    assert(!strcmp(calls[4].label, "\x82\x52\x82\x51\x82\x50"));
    assert(calls[4].x == 260 && calls[4].y == 150);
    game_settings.progress[22] = 1;
    draw(12);
    assert(drawn == 7 && widths == 2 && !strcmp(calls[2].label, labels[63]));
    game_settings.story_clear_count = 1;
    draw(16);
    assert(drawn == 7 && widths == 2 && !strcmp(calls[2].label, labels[64]));
    draw(8);
    assert(drawn == 27 && widths == 6 && !strcmp(calls[22].label, labels[20]));
    return 0;
}
