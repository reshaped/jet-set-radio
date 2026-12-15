#ifndef JGR_GRID_FADE_H
#define JGR_GRID_FADE_H

#include "draw/sprites.h"
#include "task/task.h"

typedef struct {
    Task task;
    int state;
    /* the grid draws with the texture at index number in textures. a null
     * textures, as init leaves it, draws the grid untextured */
    TextureList *textures;
    int number;
} GridFade;

/* cover the screen where step is 0 or more, and reveal it where step is
 * negative. only step's sign is read. every grid fade task paints the one
 * grid */
void start_grid_fade(GridFade *fade, float step);
/* 0 before the first fade and once a fade ends, and nonzero while one runs. a
 * fade's frame on the path advances 1 a tick. the fade ends on the first tick
 * that finds the frame at 31 or past it. 31 is one past the path's last key */
int grid_fade_state(GridFade *fade);

#endif
