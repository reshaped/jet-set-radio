#include "archives/buffers.h"
#include "save/settings.h"
#include "menu/stage_map.h"
#include "menu/garage_menu.h"
#include "task/scene.h"
#include "motion/motion.h"
#include "menu/menu.h"

int garage_screen = GARAGE_STAGE_MAP;
int garage_screen_reserved = 0;

/* the garage archive's data loads at demo_buffer. SPR, MODEL and MOTION
 * address its pointer slots */
#define SPR(offset) ((SpriteList **)(demo_buffer + (offset)))

MenuSprites menu_icons = {{SPR(0x3a4), SPR(0x474), SPR(0x474), 0, SPR(0x3dc),
                           SPR(0x4b8), SPR(0x488)}};

MenuCaptions menu_captions = {{4, 5, 0, 1, 2, 6, 3}};

MenuSprites menu_labels = {{SPR(0x4e4), SPR(0x4cc), SPR(0x4cc), SPR(0x4cc),
                            SPR(0x4d4), SPR(0x4dc), SPR(0x4c4)}};

MenuSprites menu_overlays = {{SPR(0x4d8), SPR(0x4c0), SPR(0x4c0), SPR(0x4e0),
                              SPR(0x4e0), SPR(0x4c8), SPR(0x4d0)}};

MenuIds menu_item_ids = {{GARAGE_EDITOR, GARAGE_COMBO_OR_CUBE, GARAGE_STAGE_MAP,
                          GARAGE_CHALLENGE, GARAGE_PASSPORT, GARAGE_MUSIC,
                          GARAGE_SAVE}};
float menu_frames[] = {0, 17, 30, 60, 90, 105, 120, 150};
float menu_alternate_frames[] = {0, 31, 41, 51, 61, 76, 91, 120};

#define MODEL(offset) ((Model **)(demo_buffer + (offset)))
#define MOTION(offset) ((Motion **)(demo_buffer + (offset)))

Model **map_anchors[] = {
    MODEL(0x0b8), MODEL(0x0bc), MODEL(0x0c0), MODEL(0x0c4), MODEL(0x0d4),
    MODEL(0x0d8), MODEL(0x0dc), MODEL(0x0e0), MODEL(0x0f0), MODEL(0x0f4),
    MODEL(0x0f8), MODEL(0x0fc), MODEL(0x100), MODEL(0x110), MODEL(0x0c8),
    MODEL(0x0d0), MODEL(0x0cc), MODEL(0x0e4), MODEL(0x0ec), MODEL(0x0e8),
    MODEL(0x104), MODEL(0x10c), MODEL(0x108), MODEL(0x138)};

int map_unlocks[][4] = {
    {PROGRESS_SHIBUYA_3, PROGRESS_SHIBUYA_4, PROGRESS_COMBO_AND_CUBE, -1},
    {PROGRESS_KOGANE_3, PROGRESS_KOGANE_4, PROGRESS_POTS, -1},
    {PROGRESS_BENTEN_3, PROGRESS_BENTEN_4, PROGRESS_YOYO, -1}};

/* nothing reads map_positions */
Vec3 map_positions[] = {{40, -120, -1000}, {260, 90, -1000}, {-340, 90, -1000}};

MapModels map_models = {
    {MODEL(0x140), MODEL(0x144), MODEL(0x144), MODEL(0x150), MODEL(0x148),
     MODEL(0x148), MODEL(0x148), MODEL(0x150), MODEL(0x14c), MODEL(0x14c),
     MODEL(0x14c), MODEL(0x150), MODEL(0x150), MODEL(0x150), MODEL(0x158),
     MODEL(0x15c), MODEL(0x160), MODEL(0x158), MODEL(0x15c), MODEL(0x160),
     MODEL(0x158), MODEL(0x15c), MODEL(0x160), MODEL(0x164)}};

MapMotions map_motions = {
    {MOTION(0x170), MOTION(0x174), MOTION(0x174), MOTION(0x180), MOTION(0x178),
     MOTION(0x178), MOTION(0x178), MOTION(0x180), MOTION(0x17c), MOTION(0x17c),
     MOTION(0x17c), MOTION(0x180), MOTION(0x180), MOTION(0x180), MOTION(0x188),
     MOTION(0x18c), MOTION(0x190), MOTION(0x188), MOTION(0x18c), MOTION(0x190),
     MOTION(0x188), MOTION(0x18c), MOTION(0x190), MOTION(0x194)}};

int map_reserved = 0;
