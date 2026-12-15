#ifndef JGR_STAGE_RESOURCES_H
#define JGR_STAGE_RESOURCES_H

#include "timing.h"
#include "stages/view.h"
#include "object/mission_set.h"
#include "stages/stage_time.h"
#include "draw/chunk_light.h"
#include "stages/group.h"
#include "stages/maps.h"
#include "stages/models.h"
#include "task/stage.h"

/* every write to these stores zero, so init_light_prop and
 * init_stage2_bounce copy a zero stage_object_state into their props.
 * nothing reads stage_object_reserved */
extern int stage_object_state, stage_object_reserved;

/* the props that a reactive prop releases take their models from these
 * slots. every stage group but Kogane's and the extra one fills them as it
 * starts. nothing reads the b slots. init_stage_group clears every slot
 * but stage_object_model_c and stage_object_motion_c */
extern Model *stage_object_model_a;
extern TextureList *stage_object_texture_a;
extern Motion *stage_object_motion_a;
extern Model *stage_object_model_b;
extern TextureList *stage_object_texture_b;
extern Motion *stage_object_motion_b;
extern Model *stage_object_model_c;
extern Motion *stage_object_motion_c;
extern Model *stage_object_model_d;
extern TextureList *stage_object_texture_d;

/* keep objects for start_stage_targets, which starts each target area.
 * complete runs once, with a null task, when every area's required targets
 * are done */
void init_stage_targets(Task *parent, TaskCallback complete,
                        StageObject ***objects);
void start_stage_targets(Task *);
/* counts gives each of the six areas' cell count. cell numbers the start
 * cell across all the areas, and must be less than their sum */
void init_stage_visibility(void (*enter_area)(int, int),
                           void (*change_cell)(int, int),
                           CellVisibility *visibility, CameraMap *map,
                           int count, unsigned *counts, int cell);

void set_effect_map(EffectMap *);
void set_stage_timeout(void (*callback)(void));

/* without JGR_PAL50, this multiplies by 30 in shifts */
static inline int stage_timer_ticks(int seconds)
{
#ifdef JGR_PAL50
    return seconds * GAME_TICKS_PER_SECOND;
#else
    return ((seconds << 4) - seconds) << 1;
#endif
}

/* prepare the bounds of each quad in list, which ends in null.
 * update_stage_quads tests the list until reset_stage_cells */
void set_stage_quads(void (*callback)(unsigned index, int result),
                     CellQuad **list);

/* the speed_b of every backdrop the districts set, in angle units a tick */
#define BACKDROP_B_SPEED 10

/* a null model skips its layer. a null texture list leaves the current
 * textures set. layers a and b turn by speed_a and speed_b once a tick, and
 * speed_c goes unread */
void set_stage_backdrop(Model *a, Model *b, Model *c, TextureList *ta,
                        TextureList *tb, TextureList *tc, int speed_a,
                        int speed_b, int speed_c);

/* enable the cell light at these values, with no fade. lights holds each
 * cell's values, or is null to keep these */
void init_cell_light(CellLight *lights, float r, float g, float b, float x,
                     float y, float z, float intensity, float ambient);
/* enable the cell colors at these values, with no fade. each output that
 * isn't null must stay valid until disable_cell_colors. colors holds each
 * cell's values, or is null to keep these */
void init_cell_colors(unsigned *primary, unsigned *secondary, Vec3 *direction,
                      unsigned char r, unsigned char g, unsigned char b,
                      unsigned char r2, unsigned char g2, unsigned char b2,
                      float x, float y, float z, CellColorLight *colors);

void set_stage_backdrop_mode(int);
/* set the cell light or colors to cell's entry in cell_lights or
 * cell_colors at once. each does nothing while its table is null */
void select_cell_light(int cell);
void select_cell_colors(int cell);
void set_camera_position(Vec3 *);

extern Model *backdrop_model_a, *backdrop_model_b, *backdrop_model_c;
extern TextureList *backdrop_texture_a, *backdrop_texture_b,
    *backdrop_texture_c;
extern int backdrop_speed_a, backdrop_speed_b, backdrop_speed_c;
/* stage_backdrop_active is whether layer a has a model. nothing reads
 * stage_backdrop_mode */
extern int stage_backdrop_active, stage_backdrop_mode;

#endif
