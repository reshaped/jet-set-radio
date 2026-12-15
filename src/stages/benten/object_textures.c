#include "stages/spawn_tables.h"

#define TEX(id) (&stage3_textures.set_##id.list)

TextureList *stage3_group6_textures[12] = {
    TEX(258), TEX(266), TEX(268), TEX(260), TEX(262), TEX(264),
    TEX(270), TEX(272), TEX(277), TEX(279), TEX(281), TEX(275),
};

TextureList *stage3_group7_textures[10] = {
    TEX(238), TEX(246), TEX(248), TEX(242), TEX(244),
    TEX(250), TEX(252), TEX(254), TEX(256), TEX(232),
};
TextureList *stage3_group7_b_textures[10] = {
    TEX(222), TEX(226), TEX(226), TEX(224), TEX(224),
    TEX(228), TEX(228), TEX(230), TEX(230), 0,
};
TextureList *stage3_group7_c_textures[10] = {
    TEX(240), TEX(240), TEX(240), TEX(240), TEX(240),
    TEX(240), TEX(240), TEX(240), TEX(240), 0,
};

/* start_benten_stage copies each into the stage_object_texture_ variable of
 * the same letter */
TextureList *stage3_object_texture_a = TEX(233);
TextureList *stage3_object_texture_b = TEX(234);
TextureList *stage3_object_texture_d = TEX(235);
