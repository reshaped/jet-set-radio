#ifndef JGR_SAVE_SCENE_H
#define JGR_SAVE_SCENE_H

#include "save/metadata.h"
#include "save/card.h"
#include "task/scene.h"

enum { MODE_SAVE = 0, MODE_LOAD = 1 };
enum { SELECTED, AVAILABLE, EMPTY, UNAVAILABLE };
enum { CARD_YES, CARD_NO, CARD_NO_CHOICE };

/* a SaveTask's state. the save and load dialogs share these six, and each
 * numbers its own states from CARD_LEAVE + 1. so a state past CARD_LEAVE means
 * one thing to a save and another to a load. draw_save and draw_load move
 * CARD_OPENING on to CARD_CHOOSE_SLOT once the opening animation ends */
enum {
    CARD_OPENING,
    CARD_CHOOSE_SLOT,
    CARD_BEGIN_TRANSFER,
    CARD_CONFIRM,
    CARD_WAIT_TRANSFER,
    CARD_LEAVE
};

enum {
    SAVE_SHOW_ERROR = CARD_LEAVE + 1,
    SAVE_CHECK_FILE,
    SAVE_CHECK_SPACE,
    SAVE_SHOW_RESULT,
    SAVE_WAIT_PROGRAM,
    SAVE_WAIT_DEFRAG,
    SAVE_CHECK_NETWORK,
    SAVE_WAIT_NETWORK
#ifdef NONMATCHING
    ,
    SAVE_WAIT_ATTR
#endif
};

enum {
    LOAD_SHOW_RESULT = CARD_LEAVE + 1,
    LOAD_SHOW_ERROR,
    LOAD_NEXT_GRAFFITI,
    LOAD_WAIT_GRAFFITI,
    LOAD_CHECK_NETWORK,
    LOAD_WAIT_NETWORK
};

/* the ticks a dialog shows its result for. it leaves once timer passes
 * this, or sooner on A */
enum { CARD_RESULT_TICKS = 150 };

enum {
    CARD_NO_SPACE = 2,
    CARD_IO_ERROR = 4,
    CARD_NO_PROGRAM_SPACE = 6,
    CARD_OTHER_PROGRAM = 7,
    CARD_BAD_SIGNATURE = 8,
    CARD_NO_MESSAGE = 9
};

typedef struct {
    Task task;
    int step, selected;
    float last_stick_length;
} SavePrompt;

typedef struct {
    Task task;
    unsigned state;
    int focus, slots[2], alternate_index, confirm_choice;
    float x, y, z, scale, frame;
    FileInfo existing;
    FileInfo files[2];
    DiskInfo disks[2];
    int message;
    int existing_size, blocks_needed, timer, write_program;
    int graffiti_load_index, reserved;
    int mode;
} SaveTask;

typedef void (*SaveCallback)(SaveTask *);
typedef struct {
    SaveCallback update, draw, init, destroy;
} SaveHandlers;

/* the save dialog's callbacks, then the load dialog's. create_save_dialog
 * takes save_handlers[0] for MODE_SAVE and save_handlers[1] for any other
 * mode. the port's create_save_dialog doesn't read it */
extern SaveHandlers save_handlers[2];
#ifdef JGR_JP
/* set when the player leaves the save dialog with Start while choosing a
 * slot, and cleared by init_save. once the dialog ends, the Passport menu
 * calls open_passport only if it is 0 */
extern int save_skipped;
#endif
/* game_settings.sound_mode as init_load found it. destroy_load puts it back
 * over the loaded file's */
extern int saved_sound_mode;
/* the VMU_BLOCK bytes from syMalloc that buDefragDisk works in. update_save
 * frees them once the defrag ends or fails */
extern void *defrag_buffer;
/* return the drive whose slot is SELECTED, 0 or 1, or -1 for neither */
int selected_drive(SaveTask *save);
/* set slots[0], then slots[1], from drives 0 and 1. a card the dialog can
 * use makes its slot SELECTED, but AVAILABLE while the other slot is
 * SELECTED. saving can use a card whose disk info reads, and loading one
 * whose system file's info reads. a drive with no card makes its slot EMPTY,
 * and any other failure UNAVAILABLE */
void check_slots(SaveTask *save);
Task *create_save_dialog(Task *parent, int mode);
void init_save(SaveTask *save);
void update_save(SaveTask *save);
void draw_save(SaveTask *save);
void draw_save_message(SaveTask *save);
void destroy_save(SaveTask *save);
void init_load(SaveTask *save);
void update_load(SaveTask *save);
void draw_load(SaveTask *save);
void draw_load_message(SaveTask *save);
void destroy_load(SaveTask *save);
/* return 0 while the TASK_SAVE_DIALOG task is in a save dialog state that
 * works the card, and 1 otherwise. the main task starts a soft reset only on
 * 1 */
int can_leave_card_menu(void);
#ifdef NONMATCHING
/* each passes the buffers of its dialog's reads or writes to
 * card_retire_buffer. a buffer it can't take stays the dialog's until a
 * later call */
void release_save_transfer_buffers(void);
void release_load_transfer_buffers(void);
#endif

/* the save prompt's callbacks, which create_save_prompt gives its task. the
 * prompt asks whether to save. destroy_save_prompt requests SCENE_SAVE if the
 * prompt's selected is 1, and SCENE_GARAGE if it is 0 */
void update_save_prompt(Task *task);
void draw_save_prompt(Task *task);
void init_save_prompt(Task *task);
void destroy_save_prompt(Task *task);

/* the card dialogs' prompts, four lines to a prompt, in the order of
 * prompts.c's CardPrompt. it lies at a fixed address in option_buffer, which
 * the archive loaded there fills */
extern const char **card_messages;

#endif
