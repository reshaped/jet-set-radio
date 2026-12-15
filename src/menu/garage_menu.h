#ifndef JGR_GARAGE_MENU_H
#define JGR_GARAGE_MENU_H

#include "draw/fade.h"
#include "input/input.h"
#include "sound/playback.h"

/* GarageMenu's state is the screen open now, and selection the one asked
 * for next. screen is the one whose item the carousel highlights as it comes
 * back. most screens set it as they open, and garage_screen keeps it once the
 * menu leaves. update_garage_menu deletes the open screen's task first. it
 * opens the next once find_task no longer finds the old one */
enum GarageScreen {
    GARAGE_START,
    GARAGE_CAROUSEL,
    GARAGE_STAGE_MAP,
    GARAGE_GRIND_CITY_MAP,
    GARAGE_SKATER_SELECT,
    GARAGE_CHALLENGE,
    GARAGE_EDITOR,
    GARAGE_PASSPORT,
    GARAGE_SAVE,
    GARAGE_COMBO_OR_CUBE,
    GARAGE_NOTICE,
    GARAGE_MUSIC,
    GARAGE_LEAVE
};

enum {
    GARAGE_RETURN_NONE,
    GARAGE_RETURN_MAP,
    GARAGE_RETURN_SKATER,
    GARAGE_RETURN_CHALLENGE
};

/* GarageMenu's skater_select_mode, which create_character_select hands its
 * task as the argument */
enum { SELECT_SOLO, SELECT_WITH_RIVAL, SELECT_FOR_CHALLENGE };

typedef struct {
    Task task;
    int state, selection, screen, return_mode, alternate_menu;
    SoundEffect *sound;
    int skater_select_mode;
    int new_character;
    int x, y, previous_x, previous_y;
} GarageMenu;

/* the story notices, each named by the progress that brings it.
 * garage_notice_seen marks each once it has shown. reset_game_progress
 * clears the marks, and update_load sets those a loaded save's progress has
 * passed */
#define STORY_NOTICE_START 0
#define STORY_NOTICE_SHIBUYA_3 1
#define STORY_NOTICE_GRIND_SQUARE 2
#define STORY_NOTICES 3
extern int garage_notice_seen[STORY_NOTICES];

/* make selection the screen update_garage_menu opens next. it returns 1, or
 * 0 when no garage task exists */
int set_garage_selection(int selection);
/* play sound from bank through play_effect, unless no garage task exists.
 * it returns 1 when one exists, and 0 otherwise */
int play_garage_sound(int bank, int sound);
/* garage_stick_pressed returns the PAD_ bits of mask that the stick newly
 * pushed at least halfway. update_garage_menu's last sample must reach
 * halfway, and the sample before must fall short. garage_stick_held drops the
 * second test. both return 0 when no garage task exists */
unsigned garage_stick_pressed(unsigned mask);
int garage_stick_held(unsigned mask);

typedef struct {
    Task task;
    unsigned state, ticks;
    FadeTask *fade;
    const char *text;
} GarageNotice;

typedef struct {
    Task task;
    unsigned state;
    FadeTask *fade;
    int track;
    float frame;
} MusicMenu;

typedef struct {
    Task task;
    unsigned state;
    int selection;
    float frame, left_frame, right_frame, end_frame;
    int show_options, show_text, cancelled, unavailable;
    Task *dialog;
} PassportMenu;

void update_garage_menu(Task *task);
void draw_garage_menu(Task *task);
void init_garage_menu(Task *task);
void destroy_garage_menu(Task *task);

/* the notice task shows the story notice the furthest progress calls for,
 * and marks it in garage_notice_seen. it takes no input. three seconds after
 * its fade in, it fades out and returns to the carousel */
void update_garage_notice(Task *task);
void draw_garage_notice(Task *task);
void init_garage_notice(Task *task);
void destroy_garage_notice(Task *task);

/* the jukebox plays each track as it turns to it, from track 0 on. B or
 * Start closes it and plays the garage's music again */
void update_garage_music(Task *task);
void draw_garage_music(Task *task);
void init_garage_music(Task *task);
void destroy_garage_music(Task *task);

/* the passport screen can save first, and then opens the browser once the
 * save dialog has closed. the JP release opens it only if the save
 * wasn't skipped */
void update_passport_menu(Task *task);
void draw_passport_menu(Task *task);
void init_passport_menu(Task *task);
void destroy_passport_menu(Task *task);

#endif
