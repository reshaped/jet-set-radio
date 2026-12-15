#ifndef JGR_STAGE3_RUNTIME_H
#define JGR_STAGE3_RUNTIME_H

#include "stages/view.h"
#include "stages/stage_cells.h"
#include "stages/group.h"
#include "stages/draw.h"

/* group 3 placements' model indices, named for the prop each makes */
enum BentenProp {
    BENTEN_SCRIPTED = 0,
    BENTEN_CONTACT_A = 6,
    BENTEN_BLINK_A = 11,
    BENTEN_BLINK_B = 22,
    BENTEN_PROXIMITY = 23,
    BENTEN_LOOP = 46,
    BENTEN_CONTACT_B = 47,
    BENTEN_SWING = 48,
    BENTEN_FLYING_A = 51,
    BENTEN_FLYING_B = 52,
    BENTEN_FLYING_C = 53,
    BENTEN_BILLBOARD_A = 57,
    BENTEN_BILLBOARD_B = 58,
    BENTEN_BILLBOARD_C = 59,
    BENTEN_BODY_LOOP = 65
};

/* five more group 3 indices that make flying props, and eight that make
 * animated props */
#define BENTEN_FLYING_D 60
#define BENTEN_FLYING_E 61
#define BENTEN_FLYING_F 62
#define BENTEN_FLYING_G 63
#define BENTEN_FLYING_H 64
#define BENTEN_ANIMATED_A 7
#define BENTEN_ANIMATED_B 8
#define BENTEN_ANIMATED_C 32
#define BENTEN_ANIMATED_D 33
#define BENTEN_ANIMATED_E 34
#define BENTEN_ANIMATED_F 44
#define BENTEN_ANIMATED_G 50
#define BENTEN_ANIMATED_H 66

/* group 5's model indices for a breakable and for the three UV props. group
 * 5 numbers its models apart from group 3 */
enum { BENTEN_BREAKABLE = 6 };
#define BENTEN_UV_A 3
#define BENTEN_UV_B 4
#define BENTEN_UV_C 5

/* these six tables give each cell's placements in stage_buffer, or null for
 * a cell with none. groups 0, 1, 2 and 4 point at an array of placements.
 * placement_in_row ends a walk of one at the first index below -1. groups 3
 * and 5 point at a null-terminated list of pointers */
extern Placement *stage3_group0_cells[STAGE3_CELL_COUNT];
/* group 1's rows must hold indices 0 to 87 only. in the original,
 * draw_stage3_group1 doesn't skip a negative index as the other draws do */
extern Placement *stage3_group1_cells[STAGE3_CELL_COUNT];
extern Stage3Placement *stage3_group2_cells[STAGE3_CELL_COUNT];
extern Stage3Placement **stage3_group3_cells[STAGE3_CELL_COUNT];
extern Stage3Placement *stage3_group4_cells[STAGE3_CELL_COUNT];
extern Stage3Placement **stage3_group5_cells[STAGE3_CELL_COUNT];

/* range_a_limit, stage_distance_limit and range_c_limit as
 * init_stage3_objects found them. clear_stage3_objects puts them back */
extern float stage3_saved_range_a, stage3_saved_distance, stage3_saved_range_c;

/* set data.motion and PLACEMENT_MOTION on each group 3 and group 5
 * placement whose model index has a motion. the props' constructors read
 * data.motion, so this must run before any of them is created */
void init_stage3_objects(Task *task);
void clear_stage3_objects(Task *task);
void delete_stage3_objects(Task *task);
void draw_stage3_cells(Task *task);
void change_stage3_objects(Task *task, int cell, int previous);
void spawn_stage3_group3(Task *task, int cell);
void delete_stage3_group3(Task *task, int cell);
void clear_stage3_group3(Task *task, int cell);
void spawn_stage3_group5(Task *task, int cell);
void delete_stage3_group5(Task *task, int cell);
void clear_stage3_group5(Task *task, int cell);
void spawn_stage3_group7(Task *task, int cell);
void delete_stage3_group7(Task *task, int cell);
void clear_stage3_group7(Task *task, int cell);
void spawn_stage3_npc_group(Task *task, int cell);
void delete_stage3_npc_group(Task *task, int cell);

/* init_stage_visibility's enter_area and change_cell callbacks */
void change_stage3_area(int area, int previous);
void change_stage3_cell(int cell, int previous);
void stage3_timeout(void);
void stage3_quad_callback(unsigned index, int result);
void init_stage3_collision(Task *task);
void init_stage3_attract(Task *task);
void stage3_targets_complete(Task *task);
void init_stage3_lighting(void);
/* create the props of every cell's scripted and contact placements in group
 * 3. delete_stage3_group3 and clear_stage3_group3 skip those placements, so
 * their props outlive their cells */
void spawn_persistent_stage3_props(Task *task);
void free_stage3_collision(Task *task);
void register_stage3_collision(Task *task);
void register_stage3_planes(void);
void update_stage3_lower_trains(Task *task);
void finish_stage3_attract(Task *task);
void update_stage3_lighting(int cell);
void switch_stage3_zone(Task *parent, int quad_index, unsigned result);
void trigger_stage3_motion(unsigned index, int result);

enum BillboardState {
    BILLBOARD_INIT,
    BILLBOARD_PLAY,
    BILLBOARD_HOLD,
    BILLBOARD_STOP
};

typedef struct {
    Task task;
    int state;
    Vec3 position;
    Angles rotation;
    Vec3 scale;
    TextureList *textures;
    Model *model;
    Motion *motion;
    int reserved;
    Stage3Placement *placement;
    float frame;
} Stage3Billboard;

typedef struct {
    Task task;
    int state;
    Vec3 position;
    Angles rotation;
    Vec3 scale;
    TextureList *textures;
    Model *model;
    UvAnimation *uv;
    Stage3Placement *placement;
} Stage3UvProp;

#endif
