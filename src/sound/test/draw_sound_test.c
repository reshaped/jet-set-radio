#include "system/display.h"
#include "timing.h"
#include "sound/sound_test.h"
#include "sound/sound_test_strings.h"

#ifdef __MWERKS__
#pragma opt_propagation off
#pragma opt_common_subs off
/* CodeWarrior's arm declares strlen itself, with an unsigned int result.
 * the port takes <string.h>'s */
unsigned strlen(const char *s);
#else
#include <string.h>
#endif

enum { COLUMN_SHIFT = 16 };
enum { MS_PER_SECOND = 1000, MS_PER_MINUTE = 60000, MS_PER_HOUR = 3600000 };

#define ARROW_COLOR 0xaaffffff
#define HEADING_COLOR 0xaa999933
#define TITLE_COLOR 0xaa00ffff
#define ARTIST_COLOR 0xaaffff00

#define AT(x, y) (((x) << COLUMN_SHIFT) | (y))

#ifdef __MWERKS__
/* CodeWarrior's arm spells &songs[i] by hand, as 15 * i words past songs.
 * a Song is 60 bytes */
#define SONG(i) ((Song *)((int *)songs + (((unsigned)(i) << 4) - (i))))

#include "task/stack.h"

/* njPrint's type for a call that passes the position alone, with the format
 * and values pushed before it */
typedef void (*TextPrinter)(unsigned);
static inline TextPrinter text_printer(void)
{
    register TextPrinter call;
    /* clang-format off */
    asm {
        .set noreorder
        MOV.L njPrint, call
        .set reorder
    }
    /* clang-format on */
    return call;
}

/* pop one int as stack.h's pop_argument does, but leave the compiler free
 * to schedule its write to R15 */
static inline void pop_text(void)
{
    register int *sp;
    /* clang-format off */
    asm { MOV R15, sp }
    /* clang-format on */
    ++sp;
    /* clang-format off */
    asm { MOV sp, R15 }
    /* clang-format on */
}

static inline int stack_int(register int disp)
{
    register int result;
    /* clang-format off */
    asm {
        MOV disp, R0
        MOV.L @(R0, R15), R2
        MOV R2, result
    }
    /* clang-format on */
    return result;
}

static inline void store_int(register int *dst, register int value)
{
    /* clang-format off */
    asm {
        MOV dst, R1
        MOV.L value, @R1
    }
    /* clang-format on */
}

static inline unsigned through_r4(register unsigned value)
{
    /* clang-format off */
    asm {
        .set noreorder
        MOV value, R4
        MOV R4, value
        .set reorder
    }
    /* clang-format on */
    return value;
}

int _l_divs(int, int);
typedef int (*Divider)(int, int);
static inline Divider divider(void)
{
    register Divider fn;
    /* clang-format off */
    asm {
        MOV.L _l_divs, R0
        MOV R0, fn
    }
    /* clang-format on */
    return fn;
}

/* the original pushes a row's format and any values before it computes the
 * row's position */
#define PRINT_LABEL(col, row, label, pop)                                      \
    do {                                                                       \
        push_int_argument((int)sound_test_strings.label);                      \
        {                                                                      \
            int at = (col) << COLUMN_SHIFT;                                    \
            text_printer()(at | (row));                                        \
        }                                                                      \
        pop();                                                                 \
    } while (0)

#define PRINT_VALUE(col, row, format, value)                                   \
    do {                                                                       \
        push_int_argument((int)(value));                                       \
        push_int_argument((int)sound_test_strings.format);                     \
        {                                                                      \
            int at = (col) << COLUMN_SHIFT;                                    \
            text_printer()(at | (row));                                        \
        }                                                                      \
        pop_argument_pair();                                                   \
    } while (0)

/* a title's width, which lies disp bytes above R15 while the row's artist
 * and format are pushed */
#define TITLE_WIDTH(width, disp) stack_int(disp)
#else
#define PRINT_LABEL(col, row, label, pop)                                      \
    njPrint(AT(col, row), sound_test_strings.label)
#define PRINT_VALUE(col, row, format, value)                                   \
    njPrint(AT(col, row), sound_test_strings.format, value)
#define TITLE_WIDTH(width, disp) (width)
#define through_r4(value) (value)
#define SONG(i) (&songs[i])
#endif

void draw_sound_test(SoundTest *test)
{
    char music_name[12];
    int first, second, third;
    int width1;
    /* CodeWarrior's TITLE_WIDTH reads each width back from its stack slot.
     * volatile keeps width2 and width3 in theirs. store_int writes width1 to
     * its own */
    volatile int width2, width3;
    int hours, minutes, seconds;
    int x = 8, ms, y = 5;
    int heading_at, arrow_at, stop, music;
    int heading, song_column;

    if (test->state != TEST_BROWSE) {
        return;
    }
    sound_test_name(test, music_name);
    sound_test_songs(test, &first, &second, &third);
#ifdef __MWERKS__
    /* @bug the original measures all three songs' titles, a missing song's
     * too. for index -1 it reads songs[-1], before the array */
    {
        int length = strlen(SONG(first)->title);
        unsigned n = second;
        Song *table = songs;
        register unsigned offset = n << 2;
        store_int(&width1, length);
        offset = through_r4(offset);
        {
            int length2 =
                strlen(((Song *)((int *)table + ((offset << 2) - n)))->title);
            register int *all;
            int next = third;
            /* clang-format off */
            asm {
                .set noreorder
                MOV.L songs, R2
                .set reorder
                MOV R2, all
            }
            /* clang-format on */
            width2 = length2;
            width3 =
                strlen(((Song *)(all + (((unsigned)next << 4) - next)))->title);
        }
    }
#else
    /* the port takes a missing song's width as 0 */
    width1 = first < 0 ? 0 : (int)strlen(songs[first].title);
    width2 = second < 0 ? 0 : (int)strlen(songs[second].title);
    width3 = third < 0 ? 0 : (int)strlen(songs[third].title);
#endif
    ms = (int)(test->play_ticks * 1000.0F / GAME_TICKS_PER_SECOND);
#ifdef __MWERKS__
    hours = _l_divs(ms, MS_PER_HOUR);
    ms -= hours * MS_PER_HOUR;
    minutes = _l_divs(ms, MS_PER_MINUTE);
    ms -= minutes * MS_PER_MINUTE;
    seconds = divider()(ms, MS_PER_SECOND);
#else
    hours = ms / MS_PER_HOUR;
    ms %= MS_PER_HOUR;
    minutes = ms / MS_PER_MINUTE;
    ms %= MS_PER_MINUTE;
    seconds = ms / MS_PER_SECOND;
#endif
    ms -= seconds * MS_PER_SECOND;

    njPrintSize(14);
    njPrintColor(through_r4(0xaa777777));
    x <<= COLUMN_SHIFT;
    njPrint(x | y++, sound_test_strings.end);
    njPrint(x | y++, sound_test_strings.play);
    njPrint(x | y++, sound_test_strings.stop);
    njPrint(x | y++, sound_test_strings.next);
    njPrint(x | y++, sound_test_strings.prev);
    njPrint(x | y++, sound_test_strings.next_ten);
    njPrint(x | y++, sound_test_strings.prev_ten);
    heading = 8;
    y += 2;
    njPrintColor(HEADING_COLOR);
    heading_at = heading << COLUMN_SHIFT;
    njPrint(heading_at | y, sound_test_strings.music);
    njPrintColor(ARROW_COLOR);
    arrow_at = (heading + 7) << COLUMN_SHIFT;
    njPrint(arrow_at | y, sound_test_strings.arrow);
    njPrintColor(0xaa6666bb);
    music = test->music_id;
    stop = MUSIC_STOP;
    if (music == stop) {
        PRINT_LABEL(heading + 11, y, stars, pop_text);
    } else {
        PRINT_VALUE(heading + 11, y, number, music);
    }
    njPrintColor(0xaaff00ff);
#ifdef __MWERKS__
    {
        register int ptr;
        int line;
        /* music_name lies 32 bytes above R15 until the row pushes anything.
         * CodeWarrior's arm takes its address from there */
        /* clang-format off */
        asm { MOV R15, ptr }
        /* clang-format on */
        ptr += 32;
        line = y++;
        PRINT_VALUE(heading + 15, line, string, ptr);
    }
#else
    njPrint(AT(heading + 15, y++), sound_test_strings.string, music_name);
#endif
    njPrintColor(HEADING_COLOR);
    njPrint(heading_at | y, sound_test_strings.time);
    njPrintColor(ARROW_COLOR);
    njPrint(arrow_at | y, sound_test_strings.arrow);
    njPrintColor(0xaa00aa00);
    njPrint(AT(heading + 11, y++), sound_test_strings.clock, hours, minutes,
            seconds, ms);
    song_column = 3;
    ++y;
    if (first != -1) {
        int line;
        njPrintColor(TITLE_COLOR);
        PRINT_VALUE(song_column, y, name, SONG(first)->title);
        njPrintColor(ARTIST_COLOR);
        line = y++;
        PRINT_VALUE(song_column + TITLE_WIDTH(width1, 24) + 5, line, string,
                    SONG(first)->artist);
    }
    if (second != -1) {
        char *artist;
        int line;
        njPrintColor(ARROW_COLOR);
        PRINT_LABEL(song_column, y, arrow, pop_argument);
        njPrintColor(TITLE_COLOR);
        PRINT_VALUE(song_column + 3, y, string, SONG(second)->title);
        njPrintColor(ARTIST_COLOR);
        artist = SONG(second)->artist;
        line = y++;
        PRINT_VALUE(song_column + TITLE_WIDTH(width2, 20) + 5, line, string,
                    artist);
    }
    if (third != -1) {
        njPrintColor(ARROW_COLOR);
        PRINT_LABEL(song_column, y, arrow, pop_argument);
        njPrintColor(TITLE_COLOR);
        PRINT_VALUE(song_column + 3, y, string, SONG(third)->title);
        njPrintColor(ARTIST_COLOR);
#ifdef __MWERKS__
        /* unlike PRINT_VALUE, this row ORs y into its position before
         * text_printer loads njPrint's address. stack_int(16) reads width3 */
        push_int_argument((int)SONG(third)->artist);
        push_int_argument((int)sound_test_strings.string);
        {
            int position = AT(song_column + stack_int(16) + 5, y);
            text_printer()(position);
        }
        pop_argument_pair();
#else
        PRINT_VALUE(song_column + width3 + 5, y, string, SONG(third)->artist);
#endif
    }
    njPrintColor(0xffffffff);
}
