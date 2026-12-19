#ifndef JGR_STAGE_DRAW_H
#define JGR_STAGE_DRAW_H

#include "stages/view.h"
#include "draw/ninja_state.h"
#include "stages/models.h"
#include "draw/matrix.h"
#include "stages/placements.h"

#define END_CELL_ROW()
#define POP_CELL_MATRIX() njPopMatrix(1)
#define POP_CELL_MATRIX_EX() njPopMatrixEx()
#define PLACE_CELL_UNSCALED(p) place_unscaled(p)
#define PLACE_CELL_STAGE2(p) place_stage2(p)
#define PLACE_CELL_SCALED(p) place_scaled(p)
#define DRAW_CELL_EASY(group, model, limit) draw_visible_tree_easy(model, limit)
#define DRAW_CELL_SCALED(group, model, limit)                                  \
    draw_visible_tree_scaled(model, limit)
#define DRAW_CELL_OBJECT(group, model) draw_stage_object(model)
#define BEGIN_CELL_DRAW()
#define END_CELL_DRAW()
#define BEGIN_CELL_ROW(group, cell, cursor, limit)
#define BEGIN_SHADOW_ROW(group, cell, cursor, limit)
#define SKIP_CULLED_RUN(cursor)
#define SKIP_CULLED_TREE_AFTER(cursor, restore)
#define SKIP_REPEATED_SHADOW(group, cursor, model)
#define SKIP_CULLED_TREE(cursor) SKIP_CULLED_TREE_AFTER(cursor, (void)0)

#ifdef NONMATCHING
/* the original draws these with njCnkEasyDrawObject, which has no distance
 * test. the port's version skips the meshes that fall off screen */
void draw_stage_object(Model *model);
#else
#define draw_stage_object njCnkEasyDrawObject
#endif

#if defined(DREAMCAST) && defined(NONMATCHING)
/* njCnkModDrawObject for a placement's modifier volume. the port culls a
 * single node with a unit transform when it falls off the main screen */
void scenery_modifier_draw(Model *model);
#else
#define scenery_modifier_draw njCnkModDrawObject
#endif

/* Shibuya and Kogane scale their squared near-model distances by this. it is
 * 6 while queue_busy is set and 1 otherwise */
extern float stage_detail_scale;
extern Placement **stage1_special, **stage1_single;
extern Placement **stage1_group0_cells[63], **stage1_group2_cells[63];
extern Placement *stage1_group3_cells[63], *stage1_group5_cells[63];

/* per cell, a null-terminated list of the placements that run as tasks */
extern StageObjectPlacement **stage1_group4_cells[63];

#define STAGE1_SPLIT_CELL_COUNT 4
extern int stage1_split_cells[STAGE1_SPLIT_CELL_COUNT];
extern Placement *stage1_split_a[STAGE1_SPLIT_CELL_COUNT],
    *stage1_split_b[STAGE1_SPLIT_CELL_COUNT];

/* the group draws take a cell. draw_stage1_special takes the stage area and
 * draws only in area 3 */
void draw_stage1_special(int area);
void draw_stage1_group0(int cell);
void draw_stage1_single(void);
void draw_stage1_group2(int cell);
void draw_stage1_group3(int cell);
void draw_stage1_group5(int cell);
void init_stage1_collision(Task *task);
void free_stage1_collision(Task *task);

/* queue a command that draws model under the task's matrix, posed at frame
 * of motion. replay draws it after the task has moved on. a null motion
 * draws the model unposed */
void queue_prop_draw(Task *task, TextureList *textures, Model *model,
                     Motion *motion, float frame);

/* a mesh draws only if its bounding sphere meets the view cone. its center
 * must also lie no deeper than distance. the scaled draw transforms the radii
 * of the top-level siblings */
void draw_visible_tree_scaled(Model *model, float distance);
void draw_visible_tree_simple(Model *model, float distance);
void draw_visible_tree_easy(Model *model, float distance);

/* a row of placements ends at an index below -1. -1 is an empty slot,
 * allowed only in rows whose callers skip it */
static inline int placement_in_row(const void *entry)
{
    return *(const int *)entry > -2;
}

static inline void place_model(Placement *p)
{
    njPushMatrixEx();
    njTranslateEx(&p->position);
    njRotateXYZ(0, p->rotation.x, p->rotation.y, p->rotation.z);
}

#endif
