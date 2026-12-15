#ifndef JGR_GRAFFITI_MENU_H
#define JGR_GRAFFITI_MENU_H

#include "task/transition.h"
#include "graffiti/graffiti_reader.h"

enum { GRAFFITI_SCAN, GRAFFITI_CHOOSE_SIZE, GRAFFITI_CHOOSE_ENTRY };
/* a size's grid is six rows: GRAFFITI_PER_SIZE built-in designs, then up to
 * GRAFFITI_VMU_SLOTS from the card */
enum { GRAFFITI_COLUMNS = 10, GRAFFITI_VMU_SLOTS = 26 };
enum { GRAFFITI_TOLERANCE_STEP = 16, GRAFFITI_TOLERANCE_MAX = 240 };
/* the bytes of a row of GraffitiMenu.labels, its terminator included */
enum { LABEL_BYTES = 32 };

typedef struct {
    Task task;
    int state, size;
    int selected[GRAFFITI_SIZES];
    int builtin_counts[GRAFFITI_SIZES];
    int custom_counts[GRAFFITI_SIZES];
    int load_done, drive;
    /* a card design's name and two lines of description */
    char labels[3][LABEL_BYTES];
    int save_counts[GRAFFITI_SIZES];
    int dreamkey_count;
    int load_failed, drive_ready;
    int confirmed_selection[GRAFFITI_SIZES];
} GraffitiMenu;

typedef struct {
    int by_size[GRAFFITI_SIZES];
} GraffitiIds;

typedef struct {
    unsigned short *by_size[GRAFFITI_SIZES];
} GraffitiBuffers;

/* each size's decoded pixels, in capture rectangles A, B and C */
extern GraffitiBuffers graffiti_pixel_buffers;
/* whether a DreamKey image drops its background when decoded. it starts
 * set, and choose_graffiti_entry keeps it clear while graffiti_tolerance
 * is 0 */
extern int graffiti_drop_background;

/* each is indexed by size. the count and load tables hold the file types of
 * a size's custom and saved designs. masks hold CaptureMask bits, and groups
 * GraffitiBank values */
extern GraffitiIds graffiti_custom_count_ids, graffiti_save_count_ids;
extern GraffitiIds graffiti_texture_masks, graffiti_texture_groups;
extern GraffitiIds graffiti_custom_load_ids, graffiti_save_load_ids;

/* once the reader is done, count the card's designs and move to
 * GRAFFITI_CHOOSE_SIZE. custom plus saved designs are cut to
 * GRAFFITI_VMU_SLOTS a size. DreamKey designs get the cells the fullest
 * size leaves */
void count_graffiti_saves(GraffitiMenu *menu);
void choose_graffiti_size(GraffitiMenu *menu);
void choose_graffiti_entry(GraffitiMenu *menu);
/* start loading the design under the cursor. the original requires the cursor
 * to be on a cell that holds a design. it ignores a card read that fails to
 * start. the GCC port ignores a cell past the designs. it sets load_failed for
 * a read that fails to start */
void load_graffiti_entry(GraffitiMenu *menu);
/* decode the file the reader left in demo_buffer into the size's pixels. a
 * custom or saved design's name and description go to labels before its JPEG is
 * decoded. refresh_graffiti_entry returns 1 once the pixels hold the design,
 * and 0 if the JPEG fails to decode. the GCC port also returns 0 without a
 * reader or a payload. it returns 0 too for a file whose lengths overrun the
 * payload or labels. the original trusts the file's lengths. a name of
 * LABEL_BYTES bytes or more overruns its row of labels. so does a description
 * of LABEL_BYTES + 16 bytes or more */
int refresh_graffiti_entry(GraffitiMenu *menu);

/* a saved design's text is pairs of bytes: an alphabet, then an index into
 * its table. alphabet 1 indexes graffiti_single_byte, 2 graffiti_full_width
 * and 3 graffiti_kana */
extern unsigned char graffiti_single_byte[256];
extern unsigned short graffiti_full_width[256], graffiti_kana[256];

void update_graffiti_menu(Task *task);
void draw_graffiti_menu(Task *task);
void init_graffiti_menu(GraffitiMenu *menu);
void destroy_graffiti_menu(Task *task);
/* src holds size / 2 pairs, and out needs size + 1 bytes. the GCC port ends
 * the text after the last character */
/* @bug the original ends the text at out[size], so a text with single-byte
 * pairs keeps bytes that out held before */
void decode_graffiti_text(unsigned char *out, unsigned char *src, int size);
/* a change in drive 0's readiness starts the menu over */
void check_graffiti_drive(GraffitiMenu *menu);
/* ask the reader to scan drive's directory. start_graffiti_scan returns 1
 * once the reader holds the request, and 0 if the drive isn't ready. the GCC
 * port also returns 0 without a reader or for a drive no port serves. it
 * returns 0 too unless the reader is in GRAFFITI_READER_POLL. the original
 * replaces any request the reader holds */
int start_graffiti_scan(int drive);

/* a DreamKey pixel is dropped when every channel lies within this of the
 * background's. it runs 0 through GRAFFITI_TOLERANCE_MAX */
extern unsigned graffiti_tolerance;

#endif
