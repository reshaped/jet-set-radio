#ifndef JGR_RIBBON_H
#define JGR_RIBBON_H

#include "effect/effect_motion.h"

/* each ribbon keeps its endpoints for RIBBON_HISTORY ticks, and draws at
 * most the newest RIBBON_VISIBLE pairs */
enum {
    RIBBON_HISTORY = 10,
    RIBBON_POINTS = 2 * RIBBON_HISTORY,
    RIBBON_VISIBLE = 3
};

/* history[i][j] holds ribbon i's endpoints of j ticks ago, moved by the
 * skater's position_delta each tick since. points[i] holds the newest count
 * pairs as one polygon: the first edge forward, then the second edge back.
 * colors and uv run parallel to points */
typedef struct {
    Task task;
    int visible;
    unsigned count;
    Vec3 history[2][RIBBON_HISTORY][2];
    Vec3 points[2][RIBBON_POINTS];
    unsigned colors[2][RIBBON_POINTS];
    TextureCoord uv[2][RIBBON_POINTS];
    TextureList *textures;
} RibbonTask;

#define RIBBON(task) ((RibbonTask *)(task))

/* while the motion has PLAYER_MOTION_RIBBON and the right trigger is held,
 * count grows by one a tick. it stops at RIBBON_VISIBLE, and shrinks by one
 * a tick otherwise. the ribbons show while count is 2 or more */
void update_ribbon(Task *task);
void draw_ribbon(Task *);
void init_ribbon(Task *, void *);

#endif
