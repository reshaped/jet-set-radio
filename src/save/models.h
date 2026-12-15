#ifndef JGR_SAVE_MODELS_H
#define JGR_SAVE_MODELS_H

#include "motion/motion.h"
#include "draw/matrix.h"

/* each Model * and Motion * declared here lies at a fixed address in
 * option_buffer. the archive loaded there fills it */

/* init_save sets entry 0 of save_models, save_labels and save_motions. while
 * save_work.active names a graffiti size, the entry is the graffiti title or
 * its motion. otherwise it is the save title or its motion */
extern Model *graffiti_title;
extern Model *save_title;
extern Motion *graffiti_motion;
extern Motion *save_motion;
extern Model **save_models[];
extern Model **save_labels[];
extern Motion **save_motions[];

/* the animate functions draw a list of models, each with its entry in a list
 * of motions. an entry is the address of a pointer to a model or a motion. a
 * null entry ends its list. a still is a model drawn without a motion.
 *
 * the original needs the pointer of each motion it animates to be set. it
 * needs frame to be at least 0. the functions that loop a motion need more:
 * a frame count above 0, and frame below 2^31. the port draws a still where
 * one of these fails */

/* draw the pairs of both lists up to the first null entry in either. it
 * animates a model while frame is below its motion's frame count. from then
 * on it draws a still. it returns 1 if the last pair drawn was a still, and 0
 * otherwise or for an empty list */
int animate_once(Model ***models, Motion ***motions, float frame);
/* draw every model up to the first null model entry, so motions needs an
 * entry for each. a null motion entry draws its model as a still. any other
 * loops its motion: frame is truncated, then wrapped to the motion's frame
 * count. it returns 1 if the last model drawn was a still, and 0 otherwise or
 * for an empty list */
int animate_loop(Model ***models, Motion ***motions, float frame);
/* animate_loop, but only the model at index selected is animated. the others
 * are stills */
int animate_selection(Model ***models, Motion ***motions, float frame,
                      int selected);
/* animate_selection, with the animated model drawn at a z offset */
int animate_raised(Model ***models, Motion ***motions, float frame,
                   int selected);
/* animate_raised for at most count models from index start. selected still
 * counts from the list's first model. the original needs start models in the
 * list. the port returns 0 for a shorter list, a negative start or a count
 * below 1 */
int animate_range(Model ***models, Motion ***motions, float frame, int selected,
                  int start, int count);

extern Model *menu_left;
extern Model *menu_right;
/* the markers of card slots 0 and 1 */
extern Model *first_marker;
extern Model *second_marker;
/* a card slot's two models, which draw_slot picks between by the slot's
 * status */
extern Model *idle_model;
extern Model *selected_model;

/* the lists of the three-tab menu that save_menu.c draws, defined in
 * menu/option_menu.c */
extern Model **option_title_models[];
extern Model **option_intro_models[];
extern Model **option_entry_models[];
extern Model **option_label_models[];
extern Model **option_select_models[];
extern Motion **option_title_motions[];
extern Motion **option_intro_motions[];
extern Motion **option_entry_motions[];
extern Motion **option_label_motions[];
extern Motion **option_select_motions[];

extern Model **menu_models[];
extern Model **load_models[];
extern Model **load_labels[];
extern Model **confirm_models[];
extern Model **first_marker_models[];
extern Model **second_marker_models[];
extern Motion **menu_motions[];
extern Motion **load_motions[];
extern Motion **confirm_motions[];
extern Motion **save_label_motions[];
extern Motion **load_label_motions[];
extern Motion **first_marker_motions[];
extern Motion **first_marker_still[];
extern Motion **second_marker_motions[];
extern Motion **second_marker_still[];

/* confirm_no and confirm_yes are the two choices of the confirm step. a
 * dialog's opening plays each _enter motion once, with the title's motion and
 * title_panel_motion. a _focus motion loops while its model is the one
 * selected */
extern Model *load_title;
extern Model *title_panel;
extern Model *confirm_no;
extern Model *confirm_yes;
extern Motion *load_motion;
extern Motion *title_panel_motion;
extern Motion *confirm_no_enter;
extern Motion *confirm_no_focus;
extern Motion *confirm_yes_enter;
extern Motion *confirm_yes_focus;
extern Motion *first_marker_enter;
extern Motion *first_marker_focus;
extern Motion *second_marker_enter;
extern Motion *second_marker_focus;
extern Motion *idle_enter;
extern Motion *selected_enter;

extern Motion *selected_motion;

/* the settings tab's lists, which menu/results_menu.c defines. choice_ac and
 * choice_ca hold the same two models, the sound setting's choices, in the two
 * orders. each order has motions of its own. choice_bd and choice_db do the
 * same for the vibration setting. the current setting picks the order */
extern Model **choice_intro[], **choice_intro_a[], **choice_intro_b[],
    **choice_intro_c[], **choice_intro_d[];
extern Motion **choice_intro_motions[], **choice_intro_motion_a[],
    **choice_intro_motion_b[];
extern Motion **choice_intro_motion_c[], **choice_intro_motion_d[];
extern Model **choice_frame[], **choice_headings[], **choice_ca[],
    **choice_ac[], **choice_bd[], **choice_db[];
extern Motion **choice_frame_motions[], **choice_heading_motions[],
    **choice_ca_motions[], **choice_ac_motions[];
extern Motion **choice_bd_motions[], **choice_db_motions[];

#endif
