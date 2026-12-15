#ifndef JGR_EDITOR_SAVE_H
#define JGR_EDITOR_SAVE_H

#include "archives/buffers.h"
#include "editor/editor2d.h"
#include "draw/render.h"
#include "task/task.h"

/* the save prompt. bytes is the encoded file's length, or -1 when the file
 * failed to encode or passed graffiti_save_bytes */
typedef struct {
    Task task;
    TextureList *target; /* the menu's canvas */
    int size, choice, bytes;
    Task *dialog; /* the VMU save dialog once the tag is stored, else null */
} EditorSave;

typedef struct {
    int values[3];
} GraffitiSizes;

/* each table is by tag size. graffiti_mask_bytes is the alpha mask's length,
 * and graffiti_save_bytes the most a file may take. graffiti_size_ids is the
 * slot set_graffiti stores a tag in */
extern GraffitiSizes graffiti_mask_bytes;
extern GraffitiSizes graffiti_save_bytes;
extern GraffitiSizes graffiti_size_ids;
/* the full-screen view editor_build_graffiti renders the layers through */
extern RenderScreen graffiti_screen;

/* encode save->target's layers at save->size into a file in demo_buffer, and
 * set save->bytes. it renders the layers into CANVAS_WORK, then clears it. a
 * null target leaves bytes as it was. the screen is graffiti_screen after */
void editor_build_graffiti(EditorSave *save);
/* copy the file in demo_buffer into zeroed whole VMU blocks, and hand them to
 * set_graffiti. then open the VMU save dialog as save->dialog. save->bytes
 * must be positive */
void editor_store_graffiti(EditorSave *save);
void editor_confirm_save(EditorSave *save);
void editor_save_error(EditorSave *save);
/* give input back to the tool the prompt opened over, and delete the prompt */
void editor_close_save(EditorSave *save);

/* run editor_confirm_save, or editor_save_error for a file that failed to
 * encode. once the tag is stored, wait for the VMU dialog to close. then
 * return the menu to its first screen and delete the prompt. PAD_START while
 * the dialog is open has the garage leave */
void update_editor_save(Task *task);
void draw_editor_save(Task *task);
void init_editor_save(Task *task);
void destroy_editor_save(Task *task);

#endif
