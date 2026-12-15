#include "archives/buffers.h"
#include "menu/title.h"
#include "textures/interface.h"
#include "motion/motion.h"
#include "draw/sprites.h"
#include "textures/lists.h"

unsigned title_menu_colors[3][4] = {
#include "content/title_menu_colors.inc"
};

unsigned char title_menu_order[3][4] = {
#include "content/title_menu_order.inc"
};

float title_menu_y[2][4] = {
#include "content/title_menu_y.inc"
};

/* the title archive's data loads at option_buffer. SPR, MODEL and MOTION
 * address its pointer slots */
#define SPR(offset) ((SpriteList **)(option_buffer + (offset)))
#define MODEL(offset) ((Model **)(option_buffer + (offset)))
#define MOTION(offset) ((Motion **)(option_buffer + (offset)))

SpriteList **title_menu_sprites[3] = {SPR(0x28), SPR(0x38), SPR(0x3c)};

char title_save_name[16] = {
#include "content/title_save_name.inc"
};

Camera title_camera = {
#include "content/title_camera.inc"
};

typedef struct {
    int reserved[2];
    Camera *camera;
    KeyMotion *motion;
} TitleView;

TitleView title_view = {{1, 42}, &title_camera, 0};

TextureList *title_textures[4] = {0, &title_01_set_000, 0, 0};
Model **title_models[4] = {MODEL(0x04), MODEL(0x08), MODEL(0x0c), MODEL(0x10)};
Motion **title_motions[4] = {MOTION(0x14), MOTION(0x18), MOTION(0x1c),
                             MOTION(0x20)};
