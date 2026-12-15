/* the sliding panel's initialized data, for the code in task/sliding_panel.c */
#include "task/sliding_panel.h"

/* each direction's three quads before the slide, in PanelDirection's order:
 * the frame, its edge and the backing. the draw offsets a copy of each */
static SpritePoint quads[12][4] = {
    {{128.0F, 512.0F}, {0.0F, 512.0F}, {0.0F, 0.0F}, {128.0F, 0.0F}},
    {{-256.0F, 0.0F}, {0.0F, 0.0F}, {0.0F, 512.0F}, {-256.0F, 512.0F}},
    {{-272.0F, 0.0F}, {-256.0F, 0.0F}, {-256.0F, 480.0F}, {-272.0F, 480.0F}},
    {{512.0F, 0.0F}, {640.0F, 0.0F}, {640.0F, 512.0F}, {512.0F, 512.0F}},
    {{640.0F, 0.0F}, {896.0F, 0.0F}, {896.0F, 512.0F}, {640.0F, 512.0F}},
    {{896.0F, 0.0F}, {912.0F, 0.0F}, {912.0F, 480.0F}, {896.0F, 480.0F}},
    {{0.0F, 128.0F}, {0.0F, 0.0F}, {512.0F, 0.0F}, {512.0F, 128.0F}},
    {{64.0F, -240.0F}, {576.0F, -240.0F}, {576.0F, 0.0F}, {64.0F, 0.0F}},
    {{0.0F, -240.0F}, {640.0F, -240.0F}, {640.0F, 0.0F}, {0.0F, 0.0F}},
    {{512.0F, 352.0F}, {512.0F, 480.0F}, {0.0F, 480.0F}, {0.0F, 352.0F}},
    {{64.0F, 480.0F}, {576.0F, 480.0F}, {576.0F, 720.0F}, {64.0F, 720.0F}},
    {{0.0F, 480.0F}, {640.0F, 480.0F}, {640.0F, 720.0F}, {0.0F, 720.0F}},
};
SpritePoint *panel_quads[12] = {
    quads[0], quads[1], quads[2], quads[3], quads[4],  quads[5],
    quads[6], quads[7], quads[8], quads[9], quads[10], quads[11],
};

/* a quad's corners in its texture. the frame's texture holds four pictures
 * side by side, and the edge's holds two */
#define STRIP(left, right) {{left, 0}, {right, 0}, {right, 255}, {left, 255}}
#define FRAME_STRIPS                                                           \
    {STRIP(4, 63), STRIP(68, 127), STRIP(132, 191), STRIP(196, 255)}

UV panel_horizontal_frames[4][4] = FRAME_STRIPS;
UV panel_vertical_frames[4][4] = FRAME_STRIPS;
UV panel_horizontal_edges[2][4] = {STRIP(0, 127), STRIP(128, 255)};
UV panel_vertical_edges[2][4] = {
    {{0, 255}, {0, 0}, {120, 0}, {120, 255}},
    {{128, 255}, {128, 0}, {248, 0}, {248, 255}},
};

/* the slide's offset before the panel moves and once it is in, by direction */
float panel_start[4] = {-128.0F, 128.0F, -128.0F, 128.0F};
float panel_end[4] = {272.0F, -272.0F, 240.0F, -240.0F};

/* no panel is up at the start, and the draw does nothing */
PanelState panel = {
    0,    PANEL_INACTIVE, 0,    0, 0,
    0.0F, 0.0F,           0.0F, 0, {450.0F, 640.0F, 480.0F, 320.0F, 240.0F},
    1.0F, 1.0F,
};

PanelColors panel_white = {{0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff}};
PanelColors panel_black = {{0xff000000, 0xff000000, 0xff000000, 0xff000000}};
Polygon2D panel_polygon = {0, 0, 0, 4};
PanelTextures panel_textures = {{700, 701, 702}};
/* a zero word the image holds after the panel's data. nothing reads it */
int panel_reserved[1] = {0};
