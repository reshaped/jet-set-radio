#ifndef JGR_SLIDING_PANEL_H
#define JGR_SLIDING_PANEL_H

#include "draw/rectangle.h"
#include "draw/render.h"

enum PanelDirection {
    PANEL_FROM_LEFT = 0,
    PANEL_FROM_RIGHT = 1,
    PANEL_FROM_TOP = 2,
    PANEL_FROM_BOTTOM = 3
};
/* panel.direction while no panel shows */
#define PANEL_INACTIVE (-1)
/* how many directions, textures of panel_textures, picture edges and frame
 * animation frames there are */
#define PANEL_DIRECTIONS 4
#define PANEL_TEXTURES 3
#define PANEL_EDGES 2
#define PANEL_FRAMES 4

/* offset is how far the panel's quads are moved from panel_quads, in pixels
 * along the slide. step is how far they move a tick, and target the offset
 * where the slide stops. screen and the aspects are the 3D view's, cropped to
 * what the panel leaves uncovered */
typedef struct {
    int state, direction, hold_ticks;
    int texture, edge;
    float offset, step, target;
    int frame;
    RenderScreen screen;
    float aspect_x, aspect_y;
} PanelState;

typedef struct {
    unsigned value[4];
} PanelColors;

typedef struct {
    int id[PANEL_TEXTURES];
} PanelTextures;

extern PanelState panel;
extern float panel_start[PANEL_DIRECTIONS], panel_end[PANEL_DIRECTIONS];
/* three quads for each PanelDirection, in order: the frame, the picture and
 * its black backing */
extern SpritePoint *panel_quads[3 * PANEL_DIRECTIONS];
extern UV panel_horizontal_frames[PANEL_FRAMES][4];
extern UV panel_vertical_frames[PANEL_FRAMES][4];
extern UV panel_horizontal_edges[PANEL_EDGES][4];
extern UV panel_vertical_edges[PANEL_EDGES][4];
extern PanelColors panel_white, panel_black;
extern Polygon2D panel_polygon;
extern PanelTextures panel_textures;

/* slide a panel in from direction's edge over a second. it holds for
 * hold_ticks + 1 ticks, then slides back out over a second. while a panel
 * shows, a start does nothing. texture indexes panel_textures, 0 to 2. edge
 * picks which half of that texture the picture shows, 0 or 1. the port
 * ignores a start with any of the three out of range */
void start_panel(int direction, int hold_ticks, int texture, int edge);
int panel_direction(void);
/* update_sliding_panel moves the panel by a tick. draw_sliding_panel draws
 * the panel and sets the 3D view to panel.screen, so the scene draws after
 * it */
void update_sliding_panel(void);
void draw_sliding_panel(void);
void reset_panel_screen(void);
void adjust_panel_screen(void);
void slide_panel(void);

#endif
