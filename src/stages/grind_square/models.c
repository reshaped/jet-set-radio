#include "archives/buffers.h"
#include "textures/stage6.h"
#include "stages/models.h"

#define TEX(id) &stage6_01_set_##id
#define MODEL(offset) ((Model *)(stage_buffer + STAGE6_OFFSET(offset)))

Model *stage6_group0_models[57] = {
#include "content/stage6_group0_models.inc"
};

TextureList *stage6_group0_textures[57] = {
    TEX(040), TEX(041), TEX(042), TEX(043), 0,        TEX(044), 0,
    TEX(045), TEX(047), TEX(046), TEX(048), TEX(049), TEX(050), TEX(052),
    TEX(051), TEX(053), TEX(054), TEX(055), TEX(056), TEX(057), 0,
    TEX(058), TEX(059), TEX(060), TEX(061), TEX(062), 0,        TEX(063),
    0,        TEX(064), 0,        TEX(065), 0,        TEX(067), TEX(066),
    0,        TEX(068), 0,        TEX(070), TEX(069), TEX(072), TEX(071),
    TEX(073), TEX(074), TEX(075), TEX(076), TEX(078), TEX(077), TEX(079),
    TEX(080), TEX(082), TEX(081), TEX(083), TEX(084), 0,        TEX(085),
    0,
};

Model *stage6_group0_lod_models[57] = {
#include "content/stage6_group0_lod_models.inc"
};

TextureList *stage6_group0_lod_textures[57] = {
    TEX(000), TEX(001), TEX(002), TEX(003), 0,        TEX(004), 0,
    TEX(005), TEX(006), 0,        TEX(007), TEX(008), TEX(009), TEX(010),
    0,        TEX(011), TEX(012), TEX(013), TEX(014), TEX(015), 0,
    TEX(016), TEX(017), TEX(018), TEX(019), TEX(020), 0,        TEX(021),
    0,        TEX(022), 0,        TEX(023), 0,        TEX(024), 0,
    0,        TEX(025), 0,        TEX(026), 0,        TEX(028), TEX(027),
    TEX(029), TEX(030), TEX(031), TEX(032), TEX(033), 0,        TEX(034),
    TEX(035), TEX(036), 0,        TEX(037), TEX(038), 0,        TEX(039),
    0,
};

Model *stage6_group1_models[2] = {
    MODEL(0x132c28),
    0,
};

TextureList *stage6_group1_textures[2] = {
    TEX(253),
    0,
};

Model *stage6_group2_models[9] = {
#include "content/stage6_group2_models.inc"
};

TextureList *stage6_group2_textures[9] = {
    TEX(174), TEX(175), TEX(176), TEX(177), TEX(178),
    TEX(179), TEX(180), TEX(181), 0,
};

Model *stage6_group2_lod_models[9] = {
#include "content/stage6_group2_lod_models.inc"
};

TextureList *stage6_group2_lod_textures[9] = {
    TEX(166), TEX(167), TEX(168), TEX(169), TEX(170),
    TEX(171), TEX(172), TEX(173), 0,
};

Model *stage6_group3_models[36] = {
#include "content/stage6_group3_models.inc"
};

TextureList *stage6_group3_textures[36] = {
    TEX(242), TEX(243), TEX(244), TEX(245), TEX(246), TEX(247),
    TEX(248), TEX(249), TEX(250), TEX(251), TEX(217), TEX(218),
    TEX(219), TEX(220), TEX(221), TEX(222), TEX(223), TEX(224),
    TEX(225), TEX(226), TEX(227), TEX(228), TEX(229), TEX(230),
    TEX(231), TEX(232), TEX(233), TEX(234), TEX(235), TEX(236),
    TEX(237), TEX(238), TEX(239), TEX(240), TEX(241), 0,
};

Model *stage6_group3_lod_models[36] = {
#include "content/stage6_group3_lod_models.inc"
};

TextureList *stage6_group3_lod_textures[36] = {
    TEX(207), TEX(208), TEX(209), TEX(210), TEX(211), TEX(212),
    TEX(213), TEX(214), TEX(215), TEX(216), TEX(182), TEX(183),
    TEX(184), TEX(185), TEX(186), TEX(187), TEX(188), TEX(189),
    TEX(190), TEX(191), TEX(192), TEX(193), TEX(194), TEX(195),
    TEX(196), TEX(197), TEX(198), TEX(199), TEX(200), TEX(201),
    TEX(202), TEX(203), TEX(204), TEX(205), TEX(206), 0,
};

CollisionModel *stage6_group3_collision[36] = {
#include "content/stage6_group3_collision.inc"
};
