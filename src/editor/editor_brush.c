#include "editor/editor_views.h"
#include "editor/editor2d.h"
#include "draw/render.h"

#pragma aligndata8(editor_zoom)
float editor_zoom[ZOOM_LEVELS] = {1, 2, 4};

#define FULL_SCREEN {500, 640, 480, 320, 240}
RenderScreen editor_brush_canvas_screen = FULL_SCREEN;

/* density rises with pressure, down the rows, and toward the inner passes. a
 * denser mask holds every pixel of a sparser one. the lightest row's outer
 * pass sets 2 of a tile's 16 pixels. the heaviest row's inner passes set all
 * 16 */
BrushMasks editor_brush_masks = {{{0x8020, 0xa0a0, 0xa5a5},
                                  {0xa0a0, 0xa5a5, 0xffff},
                                  {0xa5a5, 0xa5a5, 0xffff},
                                  {0xa5a5, 0xffff, 0xffff}}};

RenderScreen editor_brush_overlay_screen = FULL_SCREEN;
RenderScreen editor_brush_preview_screen = FULL_SCREEN;
