#ifndef JGR_STAGE_MAP_H
#define JGR_STAGE_MAP_H

#include "draw/sprites.h"
#include "task/task.h"
#include "motion/motion.h"

#define MAP_MARKERS 24L

enum {
    MAP_START,
    MAP_FADE_IN,
    MAP_WAIT_SCAN,
    MAP_BROWSE,
    MAP_REVEAL_CHALLENGE,
    MAP_FADE_OUT,
    MAP_LEAVE
};

/* stage_group is MAP_CANCELLED when the map closes without a destination. a
 * Tokyo-to district numbers its story missions from 0 in stage_index. its Jet
 * missions take the values below */
enum {
    MAP_CANCELLED = -1,
    TOKYO_JET_GRAFFITI = 7,
    TOKYO_JET_TECHNIQUE,
    TOKYO_JET_CRUSH
};

enum { UNLOCK_GRAFFITI, UNLOCK_TECHNIQUE };

/* the states of StageMap's marker_states. neither map's init sets
 * MARKER_LOCKED */
enum { MARKER_OPEN, MARKER_LOCKED, MARKER_HIDDEN };

enum {
    MARKER_SHIBUYA_1,
    MARKER_SHIBUYA_2,
    MARKER_SHIBUYA_3,
    MARKER_SHIBUYA_4,
    MARKER_KOGANE_1,
    MARKER_KOGANE_2,
    MARKER_KOGANE_3,
    MARKER_KOGANE_4,
    MARKER_BENTEN_1,
    MARKER_BENTEN_2,
    MARKER_BENTEN_3,
    MARKER_BENTEN_4,
    MARKER_BENTEN_5,
    MARKER_FINAL,
    MARKER_SHIBUYA_GRAFFITI,
    MARKER_SHIBUYA_TECHNIQUE,
    MARKER_SHIBUYA_CRUSH,
    MARKER_KOGANE_GRAFFITI,
    MARKER_KOGANE_TECHNIQUE,
    MARKER_KOGANE_CRUSH,
    MARKER_BENTEN_GRAFFITI,
    MARKER_BENTEN_TECHNIQUE,
    MARKER_BENTEN_CRUSH,
    MARKER_GRIND_CITY
};

typedef struct {
    Task task;
    unsigned state;
    int stage_group, stage_index;
    int selected, reserved;
    float frames[MAP_MARKERS];
    /* the Tokyo-to map copies show_cover from the garage's new_character.
     * while show_cover is set, the map draws map_cover in place of the
     * callout. the map then returns to the carousel with
     * GARAGE_RETURN_CHALLENGE once the scan ends. scanning holds
     * start_graffiti_scan's result for drive until end_map_scan clears it */
    int show_cover, drive, scanning;
    /* a MARKER_ state for each marker. the cursor moves only to MARKER_OPEN
     * markers, and the draw skips MARKER_HIDDEN ones */
    unsigned char marker_states[MAP_MARKERS];
} StageMap;

typedef struct {
    Model **refs[MAP_MARKERS];
} MapModels;

typedef struct {
    Motion **refs[MAP_MARKERS];
} MapMotions;

/* the map reads only each anchor's position, whose x and y place its marker */
extern Model **map_anchors[MAP_MARKERS];
/* each district's UNLOCK_ columns name the missions whose clears open its Jet
 * Graffiti and Jet Technique. nothing reads the last two */
extern int map_unlocks[3][4];

/* the Tokyo-to map's task callbacks. init and update read TASK_SCENE and
 * TASK_GARAGE, which must exist */
void init_stage_map_task(Task *task);
void update_stage_map_task(Task *task);
void draw_stage_map_task(Task *task);
void destroy_stage_map_task(Task *task);

/* clear map->scanning, without waiting for the scan start_graffiti_scan
 * began */
void end_map_scan(StageMap *map);

/* the farthest nearest_marker and adjacent_map_location look from the
 * selected marker */
#define MARKER_SEARCH_DISTANCE 1280.0F

/* the nearest open marker in a range of angles from the selected one, or
 * the selected marker when none counts. the range covers (low, high] and
 * [low2, high2), in degrees. a marker counts only when nearer than
 * MARKER_SEARCH_DISTANCE, and the first of two as near wins */
int nearest_marker(StageMap *map, float low, float high, float low2,
                   float high2);

/* both maps' field of view in 1/65536 turns, 120 degrees */
#define MAP_PERSPECTIVE 0x5555
/* the selected marker's scale, and the other markers' */
#define SELECTED_MARKER_SCALE 11.25F
#define MARKER_SCALE 7.5F

/* draw the map and its markers, then the selected marker's callout. a
 * marker is drawn unless it is MARKER_HIDDEN or its model or motion slot is
 * null. the selected marker plays its motion a step further each draw. the
 * others stand still as toon objects. while show_cover is set, every marker
 * stands still, and map_cover takes the callout's place */
void draw_stage_map(StageMap *map);

/* the selected marker's callout, one for each quarter of the screen. the
 * marker's quarter picks it, so the label sits toward the center */
extern SpriteList *map_lower_left;
extern SpriteList *map_upper_left;
extern SpriteList *map_lower_right;
extern SpriteList *map_upper_right;

/* each marker's model and motion, through pointer slots in the garage
 * archive. markers drawn alike share a slot */
extern MapModels map_models;
extern MapMotions map_motions;
extern Model *map_cover;
extern SpriteList *map_background;
extern SpriteList *map_caption;

#endif
