#ifndef JGR_DRAW_SCREEN_H
#define JGR_DRAW_SCREEN_H

#include "draw/render.h"

static inline void init_game_screen(RenderScreen *screen, float distance,
                                    float center_x, float center_y)
{
    screen->dist = distance;
    screen->w = 640;
    screen->h = 480;
    screen->cx = center_x;
    screen->cy = center_y;
}

#endif
