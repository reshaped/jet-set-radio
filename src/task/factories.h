#ifndef JGR_TASK_FACTORIES_H
#define JGR_TASK_FACTORIES_H

#include "task/task.h"

/* each factory creates one task under parent and returns it. most give the
 * task a fixed ID, and register_task never returns if that ID is taken */

/* return null if the camera parent exists */
Task *create_camera_parent(Task *parent);

/* take a free one of the five message IDs. with none free, the port
 * returns null */
/* @bug with none free, the original passes register_task an ID of -1 */
Task *create_message(Task *parent);
/* these two take the fixed IDs TASK_TRICK_TOTAL and TASK_AREA_MESSAGE. the
 * area message keeps updating and drawing while the queue is busy */
Task *create_trick_total_task(Task *parent);
Task *create_area_message(Task *parent);
/* return the route guide if it exists */
Task *create_route_guide(Task *parent);

/* each reserves an ID from TASK_SHARED_FIRST to TASK_SHARED_LAST. with none
 * free, both do as create_message does */
Task *create_trail_emitter(Task *parent);
Task *create_set00(Task *parent);

/* play_demo creates TASK_DEMO, which runs one demo sequence */
Task *play_demo(Task *parent);
Task *create_demo_sequence(Task *parent);
Task *create_demo_ending(Task *parent);
Task *create_save_prompt(Task *parent);

/* the two fade factories are the same: each returns the fade task if it
 * exists */
Task *create_fade_task(Task *parent);
Task *create_fade_task_alt(Task *parent);
/* the port's returns the grid fade if it exists. the original's doesn't
 * test */
Task *create_grid_fade(Task *parent);

/* the garage's screens. create_garage_mode_select and
 * create_character_select share an ID, as do the two map tasks.
 * create_records_menu and create_options_menu ignore mode */
Task *create_garage_menu(Task *parent);
Task *create_garage_mode_select(Task *parent);
Task *create_garage_carousel(Task *parent);
Task *create_garage_map_task(Task *parent);
Task *create_stage_map_task(Task *parent);
Task *create_character_select(Task *parent, int mode);
Task *create_garage_challenge(Task *parent);
Task *create_garage_notice(Task *parent);
Task *create_garage_music(Task *parent);
Task *create_passport_menu(Task *parent);
Task *create_save_menu(Task *parent);
Task *create_records_menu(Task *parent, int mode);
Task *create_options_menu(Task *parent, int mode);

Task *create_graffiti_menu(Task *parent);
Task *create_editor_menu(Task *parent);
Task *create_editor(Task *parent);
Task *create_brush(Task *parent);
Task *create_editor_save(Task *parent);

/* return the LCD task if it exists */
Task *create_lcd(Task *parent);
Task *create_vibration(Task *parent);

Task *create_effects_task(Task *parent);
Task *create_sound_driver(Task *parent, void *arg);
Task *create_sound_test(Task *parent);
Task *create_enemy_sound_task(Task *parent);

#endif
