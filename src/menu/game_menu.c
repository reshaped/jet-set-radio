#include "archives/buffers.h"
#include "menu/game_menu.h"
#include "draw/game_buffer.h"

#define METER_Z (-0.89F)
Vec3 game_meter_back[4] = {{34, 36, METER_Z},
                           {20, 50, METER_Z},
                           {276, 36, METER_Z},
                           {262, 50, METER_Z}};
Vec3 game_meter_front[4] = {
    {34, 36, -0.88F}, {20, 50, -0.88F}, {276, 36, -0.88F}, {262, 50, -0.88F}};
Vec3 game_meter_border[4] = {{36, 38, METER_Z - 0.02F},
                             {16, 52, METER_Z - 0.02F},
                             {276, 36, METER_Z - 0.02F},
                             {256, 52, METER_Z - 0.02F}};
Vec3 game_meter_label = {200, 65, METER_Z};
int game_meter_reserved[1] = {0};

SpritePoint game_label_offsets[] = {
    {-150, 0}, {150, 0}, {-150, 0}, {-160, -30}, {0, 0}, {-50, 0}, {-120, 150}};
int game_label_reserved[1] = {0};

static Vec3 offsets_a[5] = {{0}};
static Vec3 offsets_b[5] = {{0}};
static Vec3 offsets_c[2] = {{0}};

#define MODEL_SLOT(slot) ((Model **)ASSET_SLOT(game_buffer, slot))
#define MOTION_SLOT(slot) ((Motion **)ASSET_SLOT(game_buffer, slot))

#define TITLE_PART(x, y, model, intro)                                         \
    {{x, y, -1.77F},    0.0385F, PAUSE_TITLE,                                  \
     MODEL_SLOT(model), 0,       MOTION_SLOT(intro)}
#define RESUME_PART                                                            \
    {{0, 0, -1.8F},  0.0385F,         PAUSE_RESUME,                            \
     MODEL_SLOT(80), MOTION_SLOT(81), MOTION_SLOT(82)}
#define QUIT_PART                                                              \
    {{0, 0, -1.8F},  0.0385F,         PAUSE_QUIT,                              \
     MODEL_SLOT(83), MOTION_SLOT(84), MOTION_SLOT(85)}
/* the balance parts end a part list, and their last entry, with no model, is
 * its end. depth puts the balance track behind the slider, and z puts the
 * meter at the track's depth. z is a literal of its own, since -1.8F - depth
 * rounds to a different float */
#define BALANCE_PARTS(depth, z)                                                \
    {{0, 0, -1.8F - depth}, 0.0385F, PAUSE_BALANCE_TRACK,                      \
     MODEL_SLOT(86),        0,       MOTION_SLOT(87)},                         \
        {{-1.2F, -0.335F, z}, 0.0385F, PAUSE_BALANCE_METER,                    \
         MODEL_SLOT(89),      0,       MOTION_SLOT(90)},                       \
        {{0, 0.01F, -1.8F}, 0.0385F,         PAUSE_BALANCE,                    \
         MODEL_SLOT(91),    MOTION_SLOT(92), MOTION_SLOT(93)},                 \
        {{0, 0, -1.8F}, 0.0385F, PAUSE_TITLE, 0, 0, 0}

#define STANDARD_PARTS BALANCE_PARTS(0.02F, -1.82F)
#define DEEP_PARTS BALANCE_PARTS(0.04F, -1.84F)

static MenuPart parts_0[] = {TITLE_PART(0, 0, 68, 69), RESUME_PART, QUIT_PART,
                             STANDARD_PARTS};
static MenuPart parts_6[] = {TITLE_PART(0, 0, 68, 69), RESUME_PART,
                             STANDARD_PARTS};
static MenuPart parts_1[] = {TITLE_PART(0, 0, 72, 71), RESUME_PART, QUIT_PART,
                             DEEP_PARTS};
static MenuPart parts_2[] = {TITLE_PART(0, 0, 70, 73), RESUME_PART, QUIT_PART,
                             STANDARD_PARTS};
static MenuPart parts_3[] = {TITLE_PART(-0.06F, 0.03F, 74, 75), RESUME_PART,
                             QUIT_PART, STANDARD_PARTS};
static MenuPart parts_4[] = {TITLE_PART(0, 0, 76, 77), RESUME_PART, QUIT_PART,
                             STANDARD_PARTS};
static MenuPart parts_5[] = {TITLE_PART(0, 0, 78, 79), RESUME_PART, QUIT_PART,
                             STANDARD_PARTS};

MenuPart *game_menu_parts[] = {parts_0, parts_1, parts_2, parts_3,
                               parts_4, parts_5, parts_6};

/* ONE_MODEL lists one model of a group's map. ALL_A to ALL_C list all of
 * one group's */
#define ONE_MODEL(name, slot) static Model **name[] = {MODEL_SLOT(slot), 0}
#define ALL_A(name)                                                            \
    static Model **name[] = {MODEL_SLOT(3), MODEL_SLOT(2), MODEL_SLOT(5),      \
                             MODEL_SLOT(4), 0}
#define ALL_B(name)                                                            \
    static Model **name[] = {MODEL_SLOT(6), MODEL_SLOT(7),  MODEL_SLOT(8),     \
                             MODEL_SLOT(9), MODEL_SLOT(10), 0}
#define ALL_C(name)                                                            \
    static Model **name[] = {MODEL_SLOT(11), MODEL_SLOT(12), MODEL_SLOT(13),   \
                             MODEL_SLOT(14), 0}

ONE_MODEL(a0, 2);
ONE_MODEL(a1, 4);
ONE_MODEL(a2, 3);
ALL_A(a_all);
ONE_MODEL(b0, 9);
ONE_MODEL(b1, 8);
ONE_MODEL(b2, 6);
ALL_B(b_all);
ONE_MODEL(c0, 14);
ONE_MODEL(c1, 13);
ONE_MODEL(c2, 11);
ALL_C(c_all);

#define VIEW(x, y, scale, set, group)                                          \
    {{x, y, -1.4F}, scale, set, 0, offsets_##group}
static MenuView base_views[] = {
    VIEW(270, 50, 0.035F, a0, a),  VIEW(310, 290, 0.035F, a1, a),
    VIEW(490, 330, 0.032F, a2, a), VIEW(400, 230, 0.02F, a_all, a),
    VIEW(480, 270, 0.05F, b0, b),  VIEW(360, -180, 0.06F, b1, b),
    VIEW(400, 20, 0.06F, b2, b),   VIEW(440, 140, 0.028F, b_all, b),
    VIEW(130, 500, 0.08F, c0, c),  VIEW(460, 260, 0.02F, c1, c),
    VIEW(490, 360, 0.035F, c2, c), VIEW(440, 310, 0.025F, c_all, c)};

#define GROUP4(table, i) &table[i], &table[i + 1], &table[i + 2], &table[i + 3]
static MenuView *base_order[] = {GROUP4(base_views, 0), GROUP4(base_views, 4),
                                 GROUP4(base_views, 8)};
/* nothing reads game_base_groups */
MenuView **game_base_groups[] = {base_order, base_order + 4, base_order + 8};

ONE_MODEL(map_a0, 2);
ONE_MODEL(map_a1, 4);
ONE_MODEL(map_a2, 3);
ALL_A(map_a_all);
ONE_MODEL(map_b0, 9);
ONE_MODEL(map_b1, 8);
ONE_MODEL(map_b2, 6);
ONE_MODEL(map_b3, 7);
ALL_B(map_b_all);
ONE_MODEL(map_c0, 14);
ONE_MODEL(map_c1, 13);
ONE_MODEL(map_c2, 11);
ALL_C(map_c_all);
ONE_MODEL(map_d, 15);
ONE_MODEL(map_e, 16);
ONE_MODEL(map_f, 17);

/* the last view of groups 0, 1 and 2 shows the group's whole map. the
 * arguments place and scale those three views. view 0 also shows group 0's
 * whole map, at a fixed place and scale */
#define MAP_VIEWS(ax, ascale, bx, bscale, cx, cscale)                          \
    VIEW(400, 230, 0.02F, map_a_all, a), VIEW(490, 330, 0.032F, map_a2, a),    \
        VIEW(270, 50, 0.035F, map_a0, a), VIEW(310, 290, 0.035F, map_a1, a),   \
        VIEW(ax, 230, ascale, map_a_all, a), VIEW(480, 270, 0.05F, map_b0, b), \
        VIEW(400, 20, 0.06F, map_b2, b), VIEW(360, -180, 0.06F, map_b1, b),    \
        VIEW(480, 0, 0.04F, map_b3, b), VIEW(bx, 140, bscale, map_b_all, b),   \
        VIEW(460, 260, 0.02F, map_c1, c), VIEW(130, 500, 0.08F, map_c0, c),    \
        VIEW(460, 260, 0.02F, map_c1, c), VIEW(460, 260, 0.02F, map_c1, c),    \
        VIEW(490, 360, 0.035F, map_c2, c), VIEW(cx, 310, cscale, map_c_all, c)

#define MAP_ORDER(table)                                                       \
    GROUP4(table, 0), GROUP4(table, 4), GROUP4(table, 8), GROUP4(table, 12)

static MenuView map_views[] = {MAP_VIEWS(400, 0.02F, 440, 0.028F, 440, 0.025F),
                               VIEW(460, 240, 0.1F, map_d, c),
                               VIEW(470, 320, 0.038F, map_e, c),
                               VIEW(480, 200, 0.04F, map_f, c)};
static MenuView *map_order[] = {MAP_ORDER(map_views), &map_views[16],
                                &map_views[17], &map_views[18]};
MenuView **game_map_groups[] = {map_order,      map_order + 5,  map_order + 10,
                                map_order + 16, map_order + 17, map_order + 18};
int game_map_defaults[] = {4, 4, 5, 0, 0, 0};

static MenuPart compact_0[] = {TITLE_PART(0, 0, 68, 69), STANDARD_PARTS};
static MenuPart compact_6[] = {TITLE_PART(0, 0, 68, 69), STANDARD_PARTS};
static MenuPart compact_1[] = {TITLE_PART(0, 0, 72, 71), DEEP_PARTS};
static MenuPart compact_2[] = {TITLE_PART(0, 0, 70, 73), STANDARD_PARTS};
static MenuPart compact_4[] = {TITLE_PART(0, 0, 76, 77), STANDARD_PARTS};
static MenuPart compact_5[] = {TITLE_PART(0, 0, 78, 79), STANDARD_PARTS};

/* the final stage's group, 3, has no compact parts */
MenuPart *game_compact_parts[] = {compact_0, compact_1, compact_2, 0,
                                  compact_4, compact_5, compact_6};

/* the compact menu shows game_map_groups' views, so nothing reads
 * game_compact_groups */
static MenuView compact_views[] = {
    MAP_VIEWS(280, 0.022F, 320, 0.03F, 320, 0.027F)};
static MenuView *compact_order[] = {MAP_ORDER(compact_views)};
MenuView **game_compact_groups[] = {compact_order, compact_order + 5,
                                    compact_order + 10};

SpritePoint game_menu_edge[2] = {{24, 356}, {24, 400}};
static SpritePoint labels_jp[2] = {{136, 160}, {184, 200}};
static SpritePoint labels_en[2] = {{136, 205}, {184, 165}};
#if defined(JGR_EU) || defined(JGR_JP)
static SpritePoint labels_de[2] = {{136, 205}, {136, 165}};
static SpritePoint labels_fr[2] = {{86, 205}, {86, 165}};
static SpritePoint labels_es[2] = {{116, 205}, {116, 165}};
SpritePoint *game_menu_labels[] = {labels_jp, labels_en, labels_de,
                                   labels_fr, labels_es, labels_en};
#else
SpritePoint *game_menu_labels[] = {labels_jp, labels_en, labels_en,
                                   labels_en, labels_en, labels_en};
#endif
MapPlayers game_menu_initial = {{0}};
MapOverview game_menu_last = {{4, 4, 5, -1, -1, -1}};
MapAreaLimits game_area_last = {{4, 4, 5}};

unsigned game_fade_colors[4] = {0xff000000, 0xff000000, 0xff000000, 0xff000000};
SpritePoint game_fade_quad[4] = {{0, 0}, {0, 480}, {640, 480}, {640, 0}};

#define TUTORIAL_MODEL_SLOT(slot) ((Model **)ASSET_SLOT(tutorial_buffer, slot))
#define TUTORIAL_MOTION_SLOT(slot)                                             \
    ((Motion **)ASSET_SLOT(tutorial_buffer, slot))
#define TUTORIAL(model, motion, intro)                                         \
    {{0, 0, -1.8F}, 0.037F, 0, model, motion, intro}

MenuPart tutorial_parts[] = {
    TUTORIAL(TUTORIAL_MODEL_SLOT(0), TUTORIAL_MOTION_SLOT(4),
             TUTORIAL_MOTION_SLOT(3)),
    TUTORIAL(TUTORIAL_MODEL_SLOT(1), TUTORIAL_MOTION_SLOT(7),
             TUTORIAL_MOTION_SLOT(5)),
    TUTORIAL(TUTORIAL_MODEL_SLOT(2), 0, TUTORIAL_MOTION_SLOT(6)),
    TUTORIAL(0, 0, 0)};
int tutorial_reserved[1] = {0};

/* yellow, with the ends transparent. nothing reads tutorial_colors */
unsigned tutorial_colors[10] = {0x00ffff00, 0xffffff00, 0xffffff00, 0xffffff00,
                                0xffffff00, 0xffffff00, 0xffffff00, 0xffffff00,
                                0xffffff00, 0x00ffff00};
