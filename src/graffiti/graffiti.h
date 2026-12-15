#ifndef JGR_GRAFFITI_H
#define JGR_GRAFFITI_H

#include "task/task.h"
#include "motion/vec3.h"

enum { SPRAY_METER_SETUP, SPRAY_METER_ACTIVE, SPRAY_METER_HOLD };
enum { SPRAY_METER_ANIMATED, SPRAY_METER_DIRECT };
/* a notice's timer counts up from -GRAFFITI_NOTICE_TICKS to
 * GRAFFITI_NOTICE_TICKS. the notice rests while the timer is within
 * GRAFFITI_NOTICE_HOLD of zero, and slides the rest of the time */
#define GRAFFITI_NOTICE_TICKS 30
#define GRAFFITI_NOTICE_HOLD 20
/* the can count's color at capacity, red */
#define SPRAY_COUNT_FULL_COLOR 0xffff0000

typedef struct {
    Task task;
    int state;
    Vec3 position;
    /* count is the cans the skater holds, and previous the count one update
     * back. displayed trails count while a pickup flies */
    int count, previous, displayed;
    int mode, full;
    unsigned count_color;
    int notice_id, notice_timer;
    unsigned notice_color;
    int notice_visible; /* whether the notice may draw. nothing else reads it */
} GraffitiMeter;

/* the notices posted since stage play began, one for every show_graffiti or
 * set_graffiti_flag call */
extern int graffiti_count;

/* launch a can from the skater toward the screen's lower left corner. the meter
 * shows the cans held when it lands. angle_degrees aims the launch on screen: 0
 * points right, and 90 points down. angle_degrees must not be negative, and
 * angle_degrees * ANGLE_FULL_TURN / 360 must fit in an int. the original
 * requires the TASK_PLAYER and TASK_CAMERA tasks. the port makes no pickup
 * without them, a parent or a free pickup ID. it shows the cans held at once
 * instead */
void create_spray_pickup(Task *parent, int angle_degrees);
/* set the unlock flag of every graffiti picked up this stage */
void commit_graffiti(void);
/* make the score task under the TASK_HUD_ROOT task, or nothing if there is
 * none. task goes unread */
void create_graffiti_score(Task *task);
/* both post a notice that prints id as passed. set_graffiti_flag first
 * writes value to unlock flag id in the settings. show_graffiti's value goes
 * unread */
void show_graffiti(int id, int value);
void set_graffiti_flag(int id, int value);
/* make the meter show the cans held now. the original requires a live meter
 * task, and the port returns without one */
void sync_spray_count(void);
/* mode is SPRAY_METER_ANIMATED or SPRAY_METER_DIRECT. a direct meter sits at
 * gauge_direct_position and shows every can at once */
Task *create_graffiti_meter(Task *parent, int mode);
void init_graffiti_meter(GraffitiMeter *meter);
/* the skater's spray capacity must be nonzero. the original divides by it
 * unchecked */
void update_graffiti_meter(GraffitiMeter *meter);
void draw_graffiti_meter(GraffitiMeter *meter);
void destroy_graffiti_meter(Task *task);

#endif
