#ifndef JGR_EDITOR_MENU_H
#define JGR_EDITOR_MENU_H

#include "textures/texture.h"
#include "task/task.h"

/* EditorMenu.mode, the screen with input. EDITOR_MENU_SIZE deletes the
 * lettering and brush tasks. EDITOR_MENU_LETTERS moves input from the brush
 * task to the lettering task, and EDITOR_MENU_BRUSH moves it back.
 * EDITOR_MENU_SAVE_LETTERS and EDITOR_MENU_SAVE_BRUSH open the save prompt over
 * the task they name. editor_close_save goes back to that task, and a finished
 * save to EDITOR_MENU_START */
enum EditorScreen {
    EDITOR_MENU_START,
    EDITOR_MENU_FILES,
    EDITOR_MENU_SIZE,
    EDITOR_MENU_LETTERS,
    EDITOR_MENU_SAVE_LETTERS,
    EDITOR_MENU_BRUSH,
    EDITOR_MENU_SAVE_BRUSH,
    EDITOR_MENU_LEAVE
};

/* EditorMenu.phase. the menu fades in from black to EDITOR_ACTIVE. there, a
 * mode of EDITOR_MENU_LEAVE starts the fade out. EDITOR_LEAVE then queues
 * GARAGE_LEAVE */
enum {
    EDITOR_START_FADE,
    EDITOR_FADE_IN,
    EDITOR_ACTIVE,
    EDITOR_FADE_OUT,
    EDITOR_LEAVE
};

/* BANK_GARAGE's sounds, as the editor plays them */
#define GARAGE_SOUND_PAINT 1 /* a brush stroke */
#define GARAGE_SOUND_WRITE 2 /* a letter written or accented */
#define GARAGE_SOUND_DELETE 3 /* a letter deleted */
#define GARAGE_SOUND_SAVE 4 /* a finished tag */

/* EditorMenu.selection, the first screen's choice */
enum { EDITOR_BROWSE_FILES, EDITOR_NEW_TAG };

typedef struct EditorMenu EditorMenu;
struct EditorMenu {
    Task task;
    unsigned phase;
    int selection, size_choice;
    TextureList *target; /* the canvas, which the menu owns */
    /* x_start latches when Start is pressed with X held on a size 0 canvas.
     * editor_draw_x_start then draws a gray box until the next canvas. that
     * press of Start opens no exit dialog */
    int size, x_start;
    unsigned mode;
    float hold[4]; /* left's, right's, up's and down's hold counts, in ticks */
    /* the stick's position this tick, then last tick */
    int stick_x, stick_y, last_x, last_y;
    void (*draw)(EditorMenu *menu);
};

/* these act on the TASK_EDITOR menu, and without one do nothing.
 * editor_direction_repeats and editor_stick_press then return 0 */
void editor_set_menu_mode(int mode);
int editor_direction_repeats(unsigned direction);
/* the directions in mask the stick crossed half travel toward this tick */
unsigned editor_stick_press(unsigned mask);
void editor_latch_x_start(void);
void editor_draw_x_start(void);

void editor_open_menu(EditorMenu *menu);
void editor_open_files(EditorMenu *menu);
void editor_open_sizes(EditorMenu *menu);
/* make a canvas at menu->size in place of the last, and open the lettering
 * on it. it frees every model in the model pool */
void editor_start_canvas(EditorMenu *menu);
void editor_choose_mode(EditorMenu *menu);
void editor_choose_size(EditorMenu *menu);
void editor_draw_modes(EditorMenu *menu);
void editor_draw_sizes(EditorMenu *menu);

void update_editor_menu(Task *task);
void draw_editor_menu(Task *task);
void init_editor_menu(Task *task);
void destroy_editor_menu(Task *task);

#endif
