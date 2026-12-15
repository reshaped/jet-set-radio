/* data that nothing reads: three full-screen quads, pairs of global texture
 * indices, and three labels */
#include "draw/sprite_quad.h"

typedef struct {
    float x, y, z;
    unsigned color;
} ScreenVertex;

SpriteVertex screen_texture_quad[4] = {{0, 0, 0.001F, 0, 0, 0xffffffff},
                                       {640, 0, 0.001F, 1, 0, 0xffffffff},
                                       {0, 480, 0.001F, 0, 1, 0xffffffff},
                                       {640, 480, 0.001F, 1, 1, 0xffffffff}};

ScreenVertex screen_color_quad[4] = {{0, 0, 0.002F, 0x00ffffff},
                                     {640, 0, 0.002F, 0x00ffffff},
                                     {0, 480, 0.002F, 0x00ffffff},
                                     {640, 480, 0.002F, 0x00ffffff}};

SpriteVertex screen_overlay_quad[4] = {{0, 0, 1, 0, 0, 0x00ffffff},
                                       {640, 0, 1, 1, 0, 0x00ffffff},
                                       {0, 480, 1, 0, 1, 0x00ffffff},
                                       {640, 480, 1, 1, 1, 0x00ffffff}};

/* global texture indices, the same three as the sliding panel's textures */
enum { DEMO_C = 700, DEMO_B, DEMO_A };

int screen_texture_pairs[10][2] = {{-1, -1},         {DEMO_A, -1}, {-1, DEMO_A},
                                   {DEMO_B, DEMO_A}, {DEMO_B, -1}, {-1, DEMO_B},
                                   {DEMO_C, DEMO_B}, {DEMO_C, -1}, {-1, DEMO_C},
                                   {DEMO_A, DEMO_C}};

typedef struct {
    char execute[14], search[13], main[6];
    char reserved[7];
} TaskLabelText;

typedef struct {
    char *name;
    int id;
} TaskLabel;

extern TaskLabelText task_label_text;

TaskLabel task_labels[3] = {{task_label_text.execute, 2},
                            {task_label_text.search, 3},
                            {task_label_text.main, 0}};

TaskLabelText task_label_text = {"Execute Tree.", "Search Tree.", "Main.", {0}};
