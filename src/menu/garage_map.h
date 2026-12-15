#ifndef JGR_GARAGE_MAP_H
#define JGR_GARAGE_MAP_H

#include "menu/stage_map.h"

/* the Grind City map's markers fill the first GRIND_CITY_MARKERS of
 * StageMap's MAP_MARKERS slots */
enum { GRIND_CITY_MARKERS = 9 };

enum { GRIND_STORY, GRIND_JET_GRAFFITI, GRIND_JET_TECHNIQUE, GRIND_JET_CRUSH };

/* while the Grind City map runs, StageMap's selected holds one of these
 * markers. they also index the garage_map_ tables */
enum {
    MARKER_BANTAM,
    MARKER_GRIND_SQUARE,
    MARKER_BANTAM_GRAFFITI,
    MARKER_BANTAM_TECHNIQUE,
    MARKER_BANTAM_CRUSH,
    MARKER_SQUARE_GRAFFITI,
    MARKER_SQUARE_TECHNIQUE,
    MARKER_SQUARE_CRUSH,
    MARKER_TOKYO
};

typedef struct {
    Model **slots[GRIND_CITY_MARKERS];
} GarageMapModels;
typedef struct {
    Motion **slots[GRIND_CITY_MARKERS];
} GarageMapMotions;

extern GarageMapModels garage_map_models;
extern GarageMapMotions garage_map_motions;
/* the map reads only each anchor's position, whose x and y place its marker */
extern Model **garage_map_anchors[GRIND_CITY_MARKERS];

/* the Grind City map's task, which runs under the Tokyo-to map's
 * TASK_STAGE_MAP */
void init_garage_map_task(StageMap *map);
void update_garage_map_task(StageMap *map);
void draw_garage_map_task(StageMap *map);
void destroy_garage_map_task(Task *task);
/* clear map->scanning, as end_map_scan does */
void finish_map_scan(StageMap *map);
/* nearest_marker over the Grind City markers, which garage_map_anchors
 * places */
int adjacent_map_location(StageMap *map, float low, float high, float low2,
                          float high2);
void draw_garage_map(StageMap *map);

#endif
