#ifndef JGR_STAGE_DRAW56_H
#define JGR_STAGE_DRAW56_H

#include "stages/stage_cells.h"
#include "stages/stage_time.h"
#include "stages/group.h"
#include "draw/matrix.h"
#include "stages/draw.h"
#include "motion/motion.h"

static inline void place_unscaled(Placement *p)
{
    njPushMatrix(0);
    translate(p->position.x, p->position.y, p->position.z);
    njRotateXYZ(0, p->rotation.x, p->rotation.y, p->rotation.z);
}

static inline void place_scaled(TaskPlacement *p)
{
    njPushMatrixEx();
    njTranslateEx(&p->position);
    njRotateEx(&p->rotation, 0);
    njScaleEx(&p->scale);
}

#endif
