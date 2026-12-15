#ifndef JGR_RECORDS_MENU_H
#define JGR_RECORDS_MENU_H

#include "task/task.h"
#include "draw/matrix.h"
#include "motion/motion.h"
#include "save/settings.h"

typedef struct {
    Task task;
    unsigned state;
    int selection;
    Vec3 position;
    float scale, frame, scroll, target, step;
} RecordsMenu;

enum {
    RECORDS_START,
    RECORDS_SELECT,
    RECORDS_UP,
    RECORDS_DOWN,
    RECORDS_EXIT,
    RECORDS_INTRO
};

enum { TOKYO_RECORD_PAGES = DISTRICT_BANTAM * RECORD_PAGES_PER_DISTRICT };

#define ALL_RECORDS                                                            \
    (game_settings.progress[PROGRESS_SHIBUYA_3] == MISSION_CLEARED ||          \
     game_settings.story_clear_count)

/* by selected district, how far the list scrolls to keep it in view */
extern float result_scroll_positions[];
/* draw the selected records page: its district's name and completion, then
 * its rows. a row with a record shows its rank and its skater's portrait. on
 * a RECORD_STORY page, a row names its mission once the mission or the story
 * is cleared. other pages label each row with its place. each row ends with
 * its score, or on a RECORD_CRUSH page its time. the Bantam and Grind Square
 * story pages end after their first row once it is named */
void draw_record_scores(RecordsMenu *menu);

/* the selection is a records page. it wraps within the first
 * TOKYO_RECORD_PAGES pages until ALL_RECORDS holds, and within all
 * RECORD_PAGES after */
void update_records_menu(Task *task);
void draw_records_menu(RecordsMenu *menu);
void init_records_menu(Task *task);
void destroy_records_menu(Task *task);

/* the browser's models and their motions, each list ending at a null slot.
 * result_headings holds one per district, and result_cells holds one per
 * page. the four-row story pages of Shibuya and Kogane use
 * result_labels_short. a null motion draws its model still */
extern Model **result_intro[], **result_frame[], **result_labels_short[],
    **result_labels_full[];
extern Model **result_headings[], **result_cells[];
extern Motion **result_intro_motions[], **result_frame_motions[],
    **result_label_motions[];
extern Motion **result_heading_motions[], **result_cell_motions[];
/* by selected district, the first of the three districts the list shows.
 * each arrow shows while the list can scroll its way */
extern int result_top_rows[];
extern Model *result_arrow_up, *result_arrow_down;
extern Motion *result_arrow_up_motion, *result_arrow_down_motion;

#endif
