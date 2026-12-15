#ifndef JGR_STAGES_STAGE_TIME_H
#define JGR_STAGES_STAGE_TIME_H

enum { CAMERA_AREA_MAX = 6 };

/* the tick counts below advance only while stage_timer_active is set.
 * stage_area is the camera's area, and stage_area_ticks counts the ticks
 * since it changed */
extern int stage_area, stage_previous_area, stage_area_ticks;
/* stage_cell is the camera's cell. stage_area_elapsed counts each area's
 * ticks */
extern int stage_cell, stage_area_elapsed[CAMERA_AREA_MAX];
/* stage_elapsed counts the ticks up. stage_timer counts down to
 * stage_timeout, and each of stage_area_timers to stage_area_timeout */
extern int stage_elapsed, stage_area_timers[CAMERA_AREA_MAX];
extern int stage_timer, stage_timer_active;

/* the count of update_stage1_sound's calls. Shibuya's ambient sounds start
 * only when it is a multiple of 30 * GAME_TICKS_PER_SECOND */
extern unsigned stage1_sound_timer;
extern void (*stage_timeout)(void);
extern void (*stage_area_timeout)(int);

int get_stage_area(void);
int get_stage_cell(void);
void set_stage_cell(int cell);
/* area must be below CAMERA_AREA_MAX */
void set_stage_area_elapsed(int value, int area);
void set_stage_timeout(void (*callback)(void));
void set_stage_timer(int value);
int get_stage_timer(void);
void pause_stage_timer(void);
void resume_stage_timer(void);

/* the final stage's stage_timeout, which does nothing */
void stagelast_timeout(void);

#endif
