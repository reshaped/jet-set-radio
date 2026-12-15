#ifndef JGR_STAGE_MAPS_H
#define JGR_STAGE_MAPS_H

#include "collision/volume.h"
#include "collision/geometry.h"

/* a cell holds a point within bounds, inside an include volume and outside
 * every exclude volume. camera_area and camera_cell come from the first
 * cell in the map that holds the camera target */
typedef struct {
    Bounds bounds;
    ConvexVolume *include;
    unsigned include_count;
    ConvexVolume *exclude;
    unsigned exclude_count;
    int area, cell;
    int reserved[2];
} CameraCell;

typedef struct {
    CameraCell *cells;
    unsigned count;
} CameraMap;

typedef struct StageObject StageObject;

/* the first volume in the map that holds the camera position, not its
 * target, sets effect_setting. with none, it is 0 */
typedef struct {
    Bounds bounds;
    ConvexVolume volume;
    int setting;
} EffectVolume;

typedef struct {
    EffectVolume *volumes;
    unsigned count;
} EffectMap;

/* each lies in or points into its district's archive in stage_buffer. it
 * is valid only while that archive is loaded */
extern CameraMap *stage1_camera, *stage2_camera, *stage3_camera;
extern CameraMap *stage5_camera, *stage6_camera;
extern EffectMap *stage1_volumes_map, *stage2_volumes_map, *stage3_volumes_map;
extern void *stage1_special_collision, *stage2_special_collision;
extern void *stage3_special_collision, *stage5_special_collision,
    *stage6_special_collision;
extern StageObject ***stage1_object_lists, ***stage2_object_lists;
extern StageObject **stage3_object_lists[];
extern StageObject ***stage5_object_lists, ***stage6_object_lists;

/* the StageObjects of the final stage's four group targets, in order */
extern StageObject **stagelast_group_targets;

void set_stage_camera_map(CameraMap *map);
void clear_stage_camera_map(void);

/* the map update_camera_cell looks the camera target up in, or null */
extern CameraMap *stage_camera_map;

/* set stage_start_area and stage_start_cell from the first cell in map
 * that holds the stage reference. with no such cell, or no map, they keep
 * their values */
void select_start_cell(CameraMap *map);

/* the stage reference's side of plane: positive on the side its normal
 * faces, and negative on the other */
float stage_reference_side(Plane *plane);
extern Plane stage1_area_plane;

#endif
