#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "timing.h"
#include "sound/sound_test.h"
#include "sound/sound_test_strings.h"

void draw_sound_test(SoundTest *);

Song songs[] = {
    {"Track Zero", "Artist Zero"},
    {"Track One", "Artist One"},
    {"Very Long Track Title", "Artist Two"},
    {"Track Three", "Artist Three"},
};
int song_count = sizeof(songs) / sizeof(songs[0]);

SoundTestStrings sound_test_strings = {
    "END_HELP",  "PLAY_HELP",
    "STOP_HELP", "NEXT_HELP",
    "PREV_HELP", "NEXT10",
    "PREV10",    "MUSIC",
    "->",        "**",
    "%2d",       "%s",
    "TIME",      "%2d:%2d:%2d:%3d",
    "   %s",     "***STOP***",
    "TITLE",     "GARAGE",
    "DEMO1",     "DEMO2",
    "ENDING",    "STAGE_A",
};

void sound_test_name(SoundTest *test, char *buffer)
{
    if (test->music_id == MUSIC_STOP) {
        strcpy(buffer, sound_test_strings.stopped);
    } else if (test->music_id == MUSIC_TITLE) {
        strcpy(buffer, sound_test_strings.title);
    } else if (test->music_id == MUSIC_SHIBUYA_1A) {
        strcpy(buffer, sound_test_strings.stage_1_1a);
    } else {
        strcpy(buffer, "UNKNOWN");
    }
}

void sound_test_songs(SoundTest *test, int *first, int *second, int *third)
{
    if (test->music_id == MUSIC_SHIBUYA_1A) {
        *first = 0;
        *second = 1;
        *third = 2;
    } else if (test->music_id == MUSIC_TITLE) {
        *first = 3;
        *second = -1;
        *third = -1;
    } else {
        *first = -1;
        *second = -1;
        *third = -1;
    }
}

typedef struct {
    unsigned color;
    int x, y;
    char label[80];
} Printed;

static Printed lines[24];
static int count, size;
static unsigned color;

void njPrintColor(unsigned value)
{
    color = value;
}
void njPrintSize(unsigned short value)
{
    size = value;
}
void njPrint(int pos, const char *format, ...)
{
    Printed *item;
    va_list ap;
    assert(count < 24);
    item = &lines[count++];
    item->x = pos >> 16;
    item->y = pos & 0xffff;
    item->color = color;
    va_start(ap, format);
    vsnprintf(item->label, sizeof(item->label), format, ap);
    va_end(ap);
}

static void expect(int index, int x, int y, unsigned ink, const char *label)
{
    assert(index < count);
    assert(lines[index].x == x && lines[index].y == y &&
           lines[index].color == ink);
    assert(!strcmp(lines[index].label, label));
}

int main(void)
{
    SoundTest test = {0};
    draw_sound_test(&test);
    assert(!size && !color && !count);
    test.state = TEST_BROWSE;
    test.music_id = MUSIC_STOP;
    draw_sound_test(&test);
    assert(count == 14 && size == 14 && color == 0xffffffff);
    expect(0, 8, 5, 0xaa777777, sound_test_strings.end);
    expect(6, 8, 11, 0xaa777777, sound_test_strings.prev_ten);
    expect(9, 19, 14, 0xaa6666bb, "**");
    expect(10, 23, 14, 0xaaff00ff, "***STOP***");
    expect(13, 19, 15, 0xaa00aa00, " 0: 0: 0:  0");

    count = 0;
    test.music_id = MUSIC_SHIBUYA_1A;
    test.play_ticks =
        (3600 + 2 * 60 + 3) * GAME_TICKS_PER_SECOND + GAME_TICKS_PER_SECOND / 2;
    draw_sound_test(&test);
    assert(count == 22 && color == 0xffffffff);
    expect(9, 19, 14, 0xaa6666bb, " 5");
    expect(10, 23, 14, 0xaaff00ff, "STAGE_A");
    expect(13, 19, 15, 0xaa00aa00, " 1: 2: 3:500");
    expect(14, 3, 17, 0xaa00ffff, "   Track Zero");
    expect(15, 18, 17, 0xaaffff00, "Artist Zero");
    expect(16, 3, 18, 0xaaffffff, "->");
    expect(17, 6, 18, 0xaa00ffff, "Track One");
    expect(18, 17, 18, 0xaaffff00, "Artist One");
    expect(20, 6, 19, 0xaa00ffff, "Very Long Track Title");
    expect(21, 29, 19, 0xaaffff00, "Artist Two");

    count = 0;
    test.music_id = MUSIC_TITLE;
    draw_sound_test(&test);
    assert(count == 16);
    expect(10, 23, 14, 0xaaff00ff, "TITLE");
    expect(14, 3, 17, 0xaa00ffff, "   Track Three");
    expect(15, 19, 17, 0xaaffff00, "Artist Three");

    count = 0;
    test.music_id = 188;
    draw_sound_test(&test);
    assert(count == 14);
    expect(10, 23, 14, 0xaaff00ff, "UNKNOWN");
    return 0;
}
