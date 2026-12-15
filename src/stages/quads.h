#ifndef JGR_STAGE_QUADS_H
#define JGR_STAGE_QUADS_H

#include "collision/geometry.h"
#include "stages/stage_cells.h"

/* set q's center to its corners' mean. radius_squared becomes 1.2 times the
 * farthest corner's squared distance from it */
void prepare_quad(CellQuad *q);
/* whether both ends of line lie within q's bounds */
int in_quad_bounds(CellQuad *q, Line *line);
/* QUAD_FORWARD if line crosses q along q's normal, QUAD_BACKWARD if against
 * it, and 0 if it misses */
int quad_intersection(CellQuad *q, Line *line);
/* test the stage reference's move since the last call against the quads of
 * the current area, and call stage_quad_callback for each quad the move
 * crosses. it always returns -1, which update_stage_cells drops */
int update_stage_quads(void);

#endif
