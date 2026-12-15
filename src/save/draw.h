#ifndef JGR_SAVE_DRAW_H
#define JGR_SAVE_DRAW_H

#include "save/scene.h"
#include "save/models.h"
#include "menu/menu_render.h"
#include "textures/lists.h"

void njCnkDrawObject(Model *model);
/* draw card slot 0 or 1 by its status. a SELECTED slot is selected_model
 * looping selected_motion at frame. an AVAILABLE or UNAVAILABLE slot is
 * idle_model as a still. any other status draws nothing */
/* @bug for a status that draws nothing, EMPTY among them, the original
 * returns with the matrix it pushed still on the stack */
void draw_slot(int status, int slot, float frame);

/* draw a card slot's marker, then the slot. the marker is animated only for a
 * SELECTED slot while active is set. a marker's list holds one model.
 * animate_selection animates it for index 0, and draws it still for index 1.
 * loading changes nothing: the last three branches make the same call */
static inline void draw_marker(SaveTask *save, int slot, int loading,
                               int active, Model ***models, Motion ***motions,
                               Motion ***still)
{
    if (save->slots[slot] == SELECTED) {
        if (active) {
            animate_selection(models, motions, save->frame, 0);
        } else {
            animate_loop(models, still, save->frame);
        }
    } else if (save->slots[slot] == AVAILABLE ||
               (!loading && active && save->slots[slot] == UNAVAILABLE)) {
        animate_selection(models, motions, save->frame, 1);
    } else if (loading && save->slots[slot] == UNAVAILABLE) {
        animate_selection(models, motions, save->frame, 1);
    } else {
        animate_selection(models, motions, save->frame, 1);
    }
    draw_slot(save->slots[slot], slot, active ? save->frame : 0);
}

/* a selection that matches no model of confirm_models, which holds two. with
 * it animate_selection draws each model as a still */
enum { NO_SELECTION = 8 };

/* draw a dialog past its opening. active is set while the player picks a
 * slot, and choosing while the player answers the confirm step. previous is
 * the scene before the current one, which only a save reads */
static inline void draw_slots(SaveTask *save, int loading, int previous,
                              int active, int choosing)
{
#ifdef JGR_JP
    if (!loading && active) {
        if (previous != SCENE_ENDING) {
            animate_loop(menu_models, menu_motions, save->frame);
        }
    } else
#endif
    {
        if ((!loading &&
             (previous == SCENE_GARAGE || previous == SCENE_DEMO)) ||
            find_task(TASK_SAVE_MENU)) {
            animate_loop(menu_models, menu_motions, save->frame);
        }
    }
    if (loading) {
        animate_loop(load_labels, load_label_motions, save->frame);
    } else {
        animate_loop(save_labels, save_label_motions, save->frame);
    }
    /* outside the confirm step neither choice is animated: confirm_models
     * holds no model at CARD_NO_CHOICE or at NO_SELECTION */
    animate_selection(confirm_models, confirm_motions, save->frame,
                      choosing ? save->confirm_choice
                               : (active ? CARD_NO_CHOICE : NO_SELECTION));
    draw_marker(save, 0, loading, active, first_marker_models,
                first_marker_motions, first_marker_still);
    draw_marker(save, 1, loading, active, second_marker_models,
                second_marker_motions, second_marker_still);
}

#endif
