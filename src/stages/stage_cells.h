#ifndef JGR_STAGE_CELLS_H
#define JGR_STAGE_CELLS_H

#include "stages/stage_time.h"
#include "motion/vec3.h"

/* each district's cell count. stageN_attract_data gives each cell's area */
enum {
    STAGE1_CELL_COUNT = 63,
    STAGE2_CELL_COUNT = 114,
    STAGE3_CELL_COUNT = 46,
    STAGE5_CELL_COUNT = 71,
    STAGE6_CELL_COUNT = 81
};

typedef struct {
    int reserved;
    /* the cells this one sees, ended by a negative cell. it is never null:
     * an empty list is that end alone */
    int *visible;
} CellVisibility;

typedef struct {
    float red, green, blue;
    Vec3 direction;
    float intensity, ambient;
} CellLight;

typedef struct {
    unsigned red, green, blue;
} CellColor;

typedef struct {
    CellColor primary, secondary;
    Vec3 direction;
} CellColorLight;

/* quad_intersection's results, and the area of a quad tested in every area */
enum QuadCrossing {
    QUAD_FORWARD = 0x10000,
    QUAD_BACKWARD = 0x20000,
    QUAD_ANY_AREA = CAMERA_AREA_MAX
};

typedef struct {
    unsigned area; /* tested while stage_area equals it */
    Vec3 corners[4], normal;
    /* prepare_quad fills these from the corners */
    Vec3 center;
    float radius_squared;
} CellQuad;

/* a segment meets the plane where it crosses one of two triangles against
 * normal. the triangles take corners 0 to 2 and corners 1 to 3. the
 * segment must also overlap the box from min to max. resolve_plane_contacts
 * then sets the work offset of the segment's task to offset */
typedef struct StagePlane {
    Vec3 min, max;
    Vec3 corners[4], normal;
    Vec3 offset;
    int reserved[4];
} StagePlane;

typedef struct {
    unsigned counts[CAMERA_AREA_MAX];
} StageAreaCounts;

/* Shibuya's tables */
extern int stage1_attract_data[STAGE1_CELL_COUNT];
extern CellVisibility stage1_visibility[STAGE1_CELL_COUNT];
extern CellQuad *stage1_quads[];
extern StagePlane stage1_plane_0;
extern StagePlane stage1_plane_1;
extern StagePlane stage1_plane_2;
extern StagePlane stage1_plane_3;
extern StageAreaCounts stage1_area_cell_counts;
extern CellLight stage1_lights[STAGE1_CELL_COUNT];
extern CellColorLight stage1_color_lights[STAGE1_CELL_COUNT];

/* Kogane's tables. its quad list is empty */
extern int stage2_attract_data[STAGE2_CELL_COUNT];
extern CellVisibility stage2_visibility[STAGE2_CELL_COUNT];
extern CellQuad *stage2_quads[];
extern StagePlane stage2_plane_0;
extern StagePlane stage2_plane_1;
extern StagePlane stage2_plane_2;
extern StagePlane stage2_plane_3;
extern StagePlane stage2_plane_4;
extern StagePlane stage2_plane_5;
extern StagePlane stage2_plane_6;
extern StagePlane stage2_plane_7;
extern StagePlane stage2_plane_8;
extern StagePlane stage2_plane_9;
extern StagePlane stage2_plane_10;
extern StagePlane stage2_plane_11;
extern StagePlane stage2_plane_12;
extern StagePlane stage2_plane_13;
extern StageAreaCounts stage2_area_cell_counts;
extern CellLight stage2_lights[STAGE2_CELL_COUNT];
extern CellColorLight stage2_color_lights[STAGE2_CELL_COUNT];

typedef int (*RangeTest)(float x, float z);

/* Benten's draw limits for each cell. a cell's range test, where not null,
 * culls placements outside it. stage3_cell_lod_distance_sq is the squared
 * camera distance where the lod models take over */
extern RangeTest stage3_cell_range[STAGE3_CELL_COUNT];
extern float stage3_cell_lod_distance_sq[STAGE3_CELL_COUNT];
extern float stage3_cell_draw_distance_sq[STAGE3_CELL_COUNT];

/* Benten's tables */
extern int stage3_attract_data[STAGE3_CELL_COUNT];
extern CellVisibility stage3_visibility[STAGE3_CELL_COUNT];
extern CellQuad *stage3_quads[];
extern StagePlane stage3_plane_0;
extern StagePlane stage3_plane_1;
extern StagePlane stage3_plane_2;
extern StagePlane stage3_plane_3;
extern StageAreaCounts stage3_area_cell_counts;
extern CellLight stage3_lights[STAGE3_CELL_COUNT];
extern CellColorLight stage3_color_lights[STAGE3_CELL_COUNT];

/* Bantam Street's tables. every cell is in area 0 */
extern int stage5_attract_data[STAGE5_CELL_COUNT];
/* a record with a null list follows the last cell */
extern CellVisibility stage5_visibility[STAGE5_CELL_COUNT + 1];
extern StageAreaCounts stage5_area_cell_counts;
extern CellLight stage5_lights[STAGE5_CELL_COUNT];
extern CellColorLight stage5_color_lights[STAGE5_CELL_COUNT];

/* Grind Square's tables. every cell is in area 0 */
extern int stage6_attract_data[STAGE6_CELL_COUNT];
extern CellVisibility stage6_visibility[STAGE6_CELL_COUNT];
extern StageAreaCounts stage6_area_cell_counts;
extern CellLight stage6_lights[STAGE6_CELL_COUNT];
extern CellColorLight stage6_color_lights[STAGE6_CELL_COUNT];

/* the current district's cells, which init_stage_visibility and
 * set_stage_quads bind. nothing sets stage_cell_areas */
extern CellVisibility *stage_visibility;
extern CellQuad **stage_quads;
extern int *stage_cell_areas;
extern int stage_previous_cell, stage_cell_count;

/* each area's cell count. camera_area numbers the areas from 1, and
 * camera_cell numbers the cells within its area. update_stage_cells reads
 * them while camera_target_enabled is set */
extern unsigned stage_area_cells[CAMERA_AREA_MAX];
extern int camera_target_enabled, camera_area, camera_cell;

/* update_stage_cells calls these while camera_target_enabled is clear.
 * stage_lookup_area must return an area from 0 to CAMERA_AREA_MAX - 1. the
 * original stores it in stage_area unchecked, then indexes stage_area_timers
 * and stage_area_elapsed by it */
extern int (*stage_lookup_area)(void);
extern int (*stage_lookup_cell)(void);

/* called with the new area or cell before it replaces previous */
extern void (*stage_area_callback)(int area, int previous);
extern void (*stage_cell_callback)(int cell, int previous);

/* update_stage_quads passes a crossed quad's index in stage_quads, and
 * quad_intersection's result */
extern void (*stage_quad_callback)(unsigned index, int result);

extern int stage_start_area, stage_start_cell;

/* the default lookups. lookup_stage_area returns the current cell's entry
 * in stage_cell_areas. find_stage_player_cell returns the first cell whose
 * hit list holds the skater's hit, or -1 */
int lookup_stage_area(void);
int find_stage_player_cell(void);

/* each cell's hit list. reset_stage_cells sets it null, and nothing else
 * sets it */
extern struct Hit **stage_cell_hits;

/* queue the segment from start to end for the task with ID id.
 * resolve_plane_contacts writes the plane it crosses through dest, which
 * must stay valid until then. a query past the pass's last free segment
 * never returns */
void query_player_contact(Vec3 *start, Vec3 *end, StagePlane **dest, int id);

/* drop every registered plane and queued segment */
void reset_plane_contacts(void);
void resolve_plane_contacts(void);

#ifdef NONMATCHING
/* the global number of the cell that area and cell name, as camera_area
 * and camera_cell do. it returns -1 if either is out of range. the port
 * calls this where the original sums the area counts inline */
static inline int camera_global_cell(int area, int cell)
{
    unsigned base = 0;
    int i;

    if (stage_cell_count <= 0 || area < 1 || area > CAMERA_AREA_MAX ||
        cell < 0 || (unsigned)cell >= stage_area_cells[area - 1]) {
        return -1;
    }
    for (i = 0; i < area - 1; ++i) {
        if (stage_area_cells[i] > (unsigned)stage_cell_count - base) {
            return -1;
        }
        base += stage_area_cells[i];
    }
    if ((unsigned)cell >= (unsigned)stage_cell_count - base) {
        return -1;
    }
    return (int)(base + (unsigned)cell);
}
#endif

#endif
