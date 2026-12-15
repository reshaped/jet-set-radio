#ifndef JGR_HUD_METERS_H
#define JGR_HUD_METERS_H

#include "task/stage.h"
#include "task/task.h"
#include "motion/vec3.h"

/* a timer's mode, which picks its place in timer_positions. TIMER_STAGE
 * follows the stage timer, and the results modes read it only at setup */
enum {
    TIMER_STAGE,
    TIMER_RESULTS_RIGHT,
    TIMER_RESULTS_CENTER,
    TIMER_MODE_COUNT
};
enum {
    COUNTDOWN_THREE,
    COUNTDOWN_TWO,
    COUNTDOWN_ONE,
    COUNTDOWN_GO,
    COUNTDOWN_MODEL_COUNT
};

/* ticks is the time shown, and initial_ticks the stage timer at setup. age
 * counts the timer's ticks, and the countdown steps by it */
typedef struct {
    Task task;
    int state;
    Vec3 *position;
    int ticks, mode, countdown;
    int age, reserved, playing;
    float elapsed;
    int previous_countdown_index, initial_ticks;
} HudTimer;

/* health is the skater's health at the last sample. displayed is the
 * health the bar shows, which moves to it a point a tick. low and recovering
 * pulse the fill by angle */
typedef struct {
    Task task;
    int state;
    int maximum, health, previous_health, displayed;
    unsigned char low, recovering;
    int angle;
    Task *label;
    float x, y;
    int mode;
} HealthMeter;

/* the age, in ticks, at which the GO model goes and the countdown ends */
enum { HUD_COUNTDOWN_END = 108 };

/* PICKUP_LAUNCH gives a pickup one push. PICKUP_FLY then springs it toward its
 * target corner of the screen until it arrives. PICKUP_ARRIVE ends the task */
enum { PICKUP_START, PICKUP_LAUNCH, PICKUP_FLY, PICKUP_ARRIVE };

/* a pickup starts PICKUP_LAUNCH_HEIGHT above the skater's position, at depth
 * PICKUP_LAUNCH_Z */
#define PICKUP_LAUNCH_HEIGHT 10
#define PICKUP_LAUNCH_Z (-100)

/* start a health pickup flying from the skater to the health bar, and return
 * it. the bar is at the screen's top left corner. the two differ only in their
 * model. the original requires a free shared task ID and the
 * TASK_HUD_ROOT, TASK_PLAYER and TASK_CAMERA tasks. the port returns null
 * without any of them */
Task *create_small_health_effect(void);
Task *create_large_health_effect(void);

/* create_health_meter's modes. HEALTH_METER_FULL draws game_meter_sprite under
 * the bar. it places the trick total at game_meter_label, offset by the meter's
 * x and y. HEALTH_METER_BAR_ONLY draws the bar alone */
enum { HEALTH_METER_FULL, HEALTH_METER_BAR_ONLY };

/* return the health meter, creating it under parent in mode when there is
 * none. a meter that exists keeps its parent and mode */
Task *create_health_meter(Task *parent, int mode);
void draw_health_meter(HealthMeter *meter, float x, float y);
/* return the HUD timer, creating it under parent in mode when there is none.
 * a timer that exists keeps its parent and mode. the start countdown runs
 * only in TIMER_STAGE, during PLAY_RACE and the PLAY_JET_* states */
HudTimer *create_hud_timer(Task *parent, int mode);
void draw_hud_timer(HudTimer *timer);
#ifdef NONMATCHING
/* whether the start countdown is showing. engine/dc/pace.c draws no
 * midpoint picture while it is */
int hud_timer_countdown_active(void);
#endif

/* where the spray meter sits: gauge_direct_position for SPRAY_METER_DIRECT and
 * gauge_position otherwise. the two differ only in depth */
extern const Vec3 gauge_position, gauge_direct_position;

#endif
