#ifndef JGR_GAME_MENU_H
#define JGR_GAME_MENU_H

#include "motion/motion.h"
#include "draw/sprite_quad.h"

/* a MenuPart's type. PauseMenu.choice holds the type of the part the cursor
 * is on */
enum PausePart {
    PAUSE_RESUME,
    PAUSE_QUIT,
    PAUSE_BALANCE_METER,
    PAUSE_TITLE,
    PAUSE_BALANCE_TRACK,
    PAUSE_BALANCE
};

typedef struct {
    Vec3 position;
    float scale;
    int type;
    Model **model; /* null ends the part list */
    /* intro plays during PAUSE_INTRO, and motion after it */
    Motion **motion, **intro;
} MenuPart;

typedef struct {
    Vec3 position;
    float scale;
    Model ***models; /* ends with null */
    int reserved;
    Vec3 *offsets;
} MenuView;

enum { MAP_GROUP_COUNT = 6, MULTI_AREA_GROUPS = 3 };

typedef struct {
    struct Player *player[3];
} MapPlayers;

typedef struct {
    int area[MAP_GROUP_COUNT];
} MapOverview;

typedef struct {
    int last[MULTI_AREA_GROUPS];
} MapAreaLimits;

/* game_menu_last holds the area of each group's whole-map view, or -1 for a
 * group with one area. game_area_last repeats it for pause_map_area.
 * draw_pause_map starts its MapPlayers from game_menu_initial */
extern MapPlayers game_menu_initial;
extern MapOverview game_menu_last;
extern MapAreaLimits game_area_last;
extern MenuView **game_map_groups[MAP_GROUP_COUNT];
/* pause_map_group's result indexes game_menu_parts and game_compact_parts.
 * it never reaches 6, so nothing reads their seventh lists */
extern MenuPart *game_menu_parts[];
extern MenuPart *game_compact_parts[];
extern MenuPart tutorial_parts[];
/* the area whose view each group's compact menu shows */
extern int game_map_defaults[MAP_GROUP_COUNT];
extern SpritePoint *game_menu_labels[];
extern unsigned game_fade_colors[4];
extern SpritePoint game_fade_quad[4];

/* the health meter's back and front quads, in screen pixels and depth.
 * draw_health_meter moves their right corners, the back's to the maximum
 * health and the front's to the health shown. game_meter_label places the
 * trick total */
extern Vec3 game_meter_back[4];
extern Vec3 game_meter_front[4];
extern Vec3 game_meter_label;
/* where init_retry_menu places retry_label, by the choice it starts on */
extern SpritePoint game_label_offsets[];

#endif
