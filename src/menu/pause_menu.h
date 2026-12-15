#ifndef JGR_PAUSE_MENU_H
#define JGR_PAUSE_MENU_H

#include "sound/sound.h"
#include "vmu/vibration.h"
#include "text/menu.h"
#include "runtime.h"
#include "object/area_message.h"
#include "object/route_marker.h"
#include "graffiti/graffiti.h"
#include "stages/stage_time.h"
#include "draw/matrix.h"
#include "menu/game_menu.h"
#include "menu/menu_render.h"
#include "draw/rectangle.h"
#include "task/scene.h"
#include "task/stage.h"
#include "draw/fade.h"

enum { PAUSE_START, PAUSE_INTRO, PAUSE_CHOOSE, PAUSE_FADE_OUT, PAUSE_LEAVE };

enum { PAUSE_FULL, PAUSE_COMPACT };

/* the pause parts' motions repeat every PAUSE_CYCLE ticks, and the intro
 * lasts one cycle */
#define PAUSE_CYCLE 30
/* the color of the mission text beside the pause map */
#define PAUSE_TEXT_COLOR 0xffe6e600

/* nothing reads x, y, mission_name or points_to_goal. angle is read only to
 * advance it */
typedef struct {
    Task task;
    int state;
    float x, y;
    int choice, remaining;
    MenuView *view;
    int angle, frame, reserved[2];
    MenuPart *parts;
    int play_state;
    const char *mission_name;
    int area, points_to_goal;
    int mode, group;
} PauseMenu;

static inline void set_pause_hud_visible(int visible)
{
    AreaMessage *message;
    RouteMarkerTask *marker;
    GraffitiMeter *meter;

    message = (AreaMessage *)find_task(TASK_AREA_MESSAGE);
    if (message) {
        message->visible = visible;
    }
    marker = (RouteMarkerTask *)find_task(TASK_ROUTE_MARKER);
    if (marker) {
        marker->visible = visible;
    }
    meter = (GraffitiMeter *)find_task(TASK_GRAFFITI_METER);
    if (meter) {
        meter->notice_visible = visible;
    }
}

/* the full menu shows the stage's map with RESUME, QUIT and the sound
 * balance. the intro stage hides QUIT */
void init_pause_menu(PauseMenu *menu);
void update_pause_menu(PauseMenu *menu);
void draw_pause_menu(PauseMenu *menu);
void destroy_pause_menu(PauseMenu *menu);
/* Start, A or B close the compact menu, which takes no other input. the
 * EU and JP releases draw it as the full menu */
void init_compact_menu(PauseMenu *menu);
void update_compact_menu(PauseMenu *menu);
void draw_compact_menu(PauseMenu *menu);
void destroy_compact_menu(PauseMenu *menu);
/* the tutorial's menu quits to the title, and its cursor never reaches the
 * sound balance */
void init_tutorial_menu(PauseMenu *menu);
void update_tutorial_menu(PauseMenu *menu);
void draw_tutorial_menu(PauseMenu *menu);
/* pause_map_group indexes game_map_groups by the stage's group, and
 * pause_map_area picks the view in it for the current area */
int pause_map_group(void);
int pause_map_area(int group);
void draw_pause_map(PauseMenu *menu);
void draw_pause_parts(PauseMenu *menu);

void draw_pause_marker(PauseMenu *menu, int angle, Model *model, Motion *motion,
                       float size, float depth, Vec3 point);

/* mode is PAUSE_FULL or PAUSE_COMPACT, but Shibuya's tutorial stage opens
 * the tutorial's menu. a pause menu already open is returned as it is */
Task *create_pause_menu(Task *parent, int mode);

/* the compact menu writes these, and reads back only compact_fade */
extern FadeTask *compact_fade;
extern float compact_length;
extern float compact_previous_length;
extern int compact_previous_angle;

#endif
