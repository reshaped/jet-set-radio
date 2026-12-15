#include "effect/player_effect_data.h"
#include "timing.h"

EffectFrames skate_spark_frames[2] = {
    {{0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}},
    {{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
      1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}},
};

EffectFrames skate_track_frames[2] = {
    {{0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
      1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}},
    {{1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
      1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1}},
};

int hit_trail_models[HIT_TRAIL_FRAMES] = {20, 21, 22, 23, 24, 25, 26, 27,
                                          28, 29, 30, 31, 32, 33, 34, 35};

int hit_spawn_ages[HIT_SPAWNS] = {FRAMES(1), FRAMES(24), FRAMES(60),
                                  FRAMES(82)};
int grind_skate_masks[15] = {
    GRIND_BOTH_SKATES, GRIND_BOTH_SKATES, GRIND_BOTH_SKATES, GRIND_BOTH_SKATES,
    GRIND_BOTH_SKATES, GRIND_BOTH_SKATES, GRIND_BOTH_SKATES, GRIND_SKATE_1,
    GRIND_SKATE_0,     GRIND_SKATE_0,     GRIND_SKATE_0,     GRIND_BOTH_SKATES,
    GRIND_BOTH_SKATES, GRIND_BOTH_SKATES, GRIND_BOTH_SKATES};
int ribbon_endpoints[4] = {0, 1, 2, 3};

TextureCoord ribbon_uv[4] = {{0, 0}, {127, 0}, {0, 127}, {127, 127}};

TrailSettings player_trail_settings = {
    0,
    0,
    {{1.0F, 1.0F, 1.0F, 1.0F}, {1.0F, 1.0F, 1.0F, 1.0F}},
    {{1.0F, 1.0F, 1.0F, 1.0F}, {1.0F, 1.0F, 1.0F, 1.0F}},
    {{0, 0.5F}, {0, 1.0F}},
    {{1.0F, 0.5F}, {1.0F, 1.0F}},
    1,
    NJD_COLOR_BLENDING_SRCALPHA,
    NJD_COLOR_BLENDING_ONE};

int skate_track_corners[2][4] = {{8, 9, 10, 11}, {12, 13, 14, 15}};
