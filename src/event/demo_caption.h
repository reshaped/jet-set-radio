#ifndef JGR_DEMO_CAPTION_H
#define JGR_DEMO_CAPTION_H

#include "task/task.h"

enum CaptionState {
    CAPTION_INIT = 0,
    CAPTION_WAIT = 1,
    CAPTION_VISIBLE = 2,
    CAPTION_DELETE = 6
};

/* the demo's message is one message task under the demo sequence. the
 * first show_demo_message or center_demo_message creates it, and each
 * sets its text. clear_demo_message deletes it */
void show_demo_message(float x, float y, char *text);
void center_demo_message(char *text);
void clear_demo_message(void);
/* each call shows a caption for frames 30 Hz frames. each caption is a task
 * of its own under the demo sequence. none shows when no demo task ID is free.
 * a call copies 255 bytes of text, which must all be readable. $n ends a line.
 * the lines run down from a fixed height, 24 apart, each centered across
 * the screen. x and y go unread. show_centered_caption shows one only
 * when the game's language is lang. the others show one only in the
 * language their names give */
void show_centered_caption(char *text, int frames, int lang);
void show_japanese_caption(float x, float y, char *text, int frames);
void show_english_caption(float x, float y, char *text, int frames);
void show_german_caption(float x, float y, char *text, int frames);
void show_french_caption(float x, float y, char *text, int frames);
void show_spanish_caption(float x, float y, char *text, int frames);
void show_italian_caption(float x, float y, char *text, int frames);
/* the demo sequence's task. track goes unread, so CUE_SELECT_TRACK, which
 * passes its track here and drops the result, does nothing */
Task *get_demo_sequence(int track);
void play_caption_track(int track);
/* fade the screen in from black, unless a fade is running */
void fade_in_demo(void);

#endif
