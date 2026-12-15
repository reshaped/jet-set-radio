#ifndef JGR_SOUND_TEST_H
#define JGR_SOUND_TEST_H

#include "runtime.h"
#include "sound/stream.h"

enum SoundTestState { TEST_LOCKED, TEST_ENTER, TEST_BROWSE, TEST_EXIT };
enum { TEST_CODE_BEGIN = 0, TEST_CODE_COMPLETE = 17 };

typedef struct {
    Task task;
    /* step counts the unlock code's buttons pressed in order, from
     * TEST_CODE_BEGIN to TEST_CODE_COMPLETE. music_id is the playlist shown */
    int state, step, reserved_input, music_id;
    int reserved[2];
    /* entering is set from the code's first button until the code ends.
     * code_ticks counts the ticks since that button. playing is set while
     * streams[STREAM_MUSIC] plays, and previous_playing holds playing's value
     * from the tick before. play_ticks counts the ticks since
     * streams[STREAM_MUSIC] began to play. status is streams[STREAM_MUSIC]'s
     * ADX_ state */
    int code_ticks, entering, playing, previous_playing, play_ticks, status;
    SoundTask *sound;
    SoundDriver *driver;
} SoundTest;

typedef struct {
    char title[30], artist[30];
} Song;

/* the sound test's song credits, song_count of them. sound_test_songs picks up
 * to three for a playlist */
extern Song songs[];
extern int song_count;

/* init_sound_test keeps the sound task and the sound driver. it reads the sound
 * task's music_id, so that task must exist */
void init_sound_test(Task *task);

/* update_sound_test_status must run first: the timer zeroes play_ticks as
 * playback starts. a code left unfinished for 9 seconds resets the test */
void update_sound_test_status(SoundTest *test);
void update_sound_test_timer(SoundTest *test);

/* each returns the next SoundTestState. the code and the browsing read
 * controller 3, buttons[2] */
int check_sound_test_code(SoundTest *test);
int enter_sound_test(SoundTest *test);
int browse_sound_test(SoundTest *test);
int leave_sound_test(SoundTest *test);

/* buffer must hold 11 bytes, the longest label and its NUL */
void sound_test_name(SoundTest *test, char *buffer);
/* set the index in songs of each of the playlist's songs, up to three. each
 * output it doesn't need gets -1. first, second and third must be distinct */
void sound_test_songs(SoundTest *test, int *first, int *second, int *third);

/* draw_sound_test draws nothing outside TEST_BROWSE */
void update_sound_test(SoundTest *test);
void draw_sound_test(SoundTest *test);
void destroy_sound_test(Task *task);

#endif
