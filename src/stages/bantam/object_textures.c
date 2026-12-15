#include "textures/stage5.h"
#include "stages/spawn_tables.h"

TextureList *stage5_group5_textures[16] = {
    0,
    &stage5_01_set_118,
    &stage5_01_set_126,
    &stage5_01_set_130,
    &stage5_01_set_136,
    &stage5_01_set_140,
    &stage5_01_set_144,
    &stage5_01_set_150,
    &stage5_01_set_154,
    &stage5_01_set_158,
    &stage5_01_set_162,
    &stage5_01_set_166,
    &stage5_01_set_172,
    &stage5_01_set_178,
    &stage5_01_set_184,
    &stage5_01_set_188,
};
TextureList *stage5_group6_textures[16] = {
    &stage5_01_set_117, &stage5_01_set_120, &stage5_01_set_128,
    &stage5_01_set_132, &stage5_01_set_138, &stage5_01_set_142,
    &stage5_01_set_146, &stage5_01_set_152, &stage5_01_set_156,
    &stage5_01_set_160, &stage5_01_set_164, &stage5_01_set_168,
    &stage5_01_set_174, &stage5_01_set_180, &stage5_01_set_186,
    &stage5_01_set_190,
};
TextureList *stage5_group6_b_textures[16] = {
    0,
    &stage5_01_set_122,
    &stage5_01_set_134,
    &stage5_01_set_134,
    &stage5_01_set_134,
    &stage5_01_set_134,
    &stage5_01_set_134,
    &stage5_01_set_148,
    &stage5_01_set_170,
    &stage5_01_set_170,
    &stage5_01_set_170,
    &stage5_01_set_170,
    &stage5_01_set_176,
    0,
    &stage5_01_set_182,
    &stage5_01_set_182,
};
TextureList *stage5_group6_c_textures[16] = {0};

/* bind_stage5_objects copies a, b and d into the stage_object_texture_
 * variables of the same letter */
TextureList *stage5_texture_a = &stage5_01_set_112;
TextureList *stage5_texture_b = &stage5_01_set_113;
TextureList *stage5_texture_d = &stage5_01_set_114;
TextureList *stage5_train_texture = &stage5_01_set_462;

typedef struct {
    int type, index;
    Vec3 center;
    float radius_squared;
} StageRegion;

/* this table repeats Grind Square's stage6_regions record for record.
 * nothing reads either table */
StageRegion stage5_regions[4] = {
    {18, 0, {1281.41F, -30.92F, 70.1844F}, 40000.0F},
    {18, 1, {-783.521F, -177.18F, -852.601F}, 10000.0F},
    {18, 1, {1228.397F, -182.34F, -154.135F}, 10000.0F},
    {18, 2, {1138.391F, -32.5444F, -1150.82F}, 40000.0F},
};
