#include "save/models.h"

/* a motion list of null entries draws every model of its list as a still */
Model **menu_models[] = {&menu_left, &menu_right, 0};
Motion **menu_motions[3] = {0};

Model **save_models[] = {&save_title,
                         &title_panel,
                         &confirm_no,
                         &confirm_yes,
                         &first_marker,
                         &second_marker,
                         0};
Motion **save_motions[] = {&save_motion,
                           &title_panel_motion,
                           &confirm_no_enter,
                           &confirm_yes_enter,
                           &first_marker_enter,
                           &second_marker_enter,
                           0};
Model **save_labels[] = {&save_title, &title_panel, 0};
Motion **save_label_motions[3] = {0};

Model **load_models[] = {&load_title,  &title_panel,    &confirm_no,
                         &confirm_yes, &first_marker,   &second_marker,
                         &idle_model,  &selected_model, 0};
Motion **load_motions[] = {
    &load_motion,       &title_panel_motion, &confirm_no_enter,
    &confirm_yes_enter, &first_marker_enter, &second_marker_enter,
    &idle_enter,        &selected_enter,     0};
Model **load_labels[] = {&load_title, &title_panel, 0};
Motion **load_label_motions[3] = {0};

/* in the order of CARD_YES and CARD_NO, which draw_slots indexes them by */
Model **confirm_models[] = {&confirm_yes, &confirm_no, 0};
Motion **confirm_motions[] = {&confirm_yes_focus, &confirm_no_focus, 0};
Model **first_marker_models[] = {&first_marker, 0};
Motion **first_marker_motions[] = {&first_marker_focus, 0};
Motion **first_marker_still[2] = {0};
Model **second_marker_models[] = {&second_marker, 0};
Motion **second_marker_motions[] = {&second_marker_focus, 0};
Motion **second_marker_still[2] = {0};
