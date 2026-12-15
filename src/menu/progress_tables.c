#include "menu/results.h"
#include "hud/hud_meters.h"
#include "motion/vec3.h"

const unsigned char progress_quarters[6] = {0, 5, 10, 15, 20, 25};
const unsigned char progress_fifths[6] = {0, 4, 8, 12, 16, 20};
const unsigned char progress_ignored[6] = {0, 0, 0, 0, 0, 0};
const unsigned char progress_full[6] = {0, 20, 40, 60, 80, 100};

const Vec3 gauge_position = {50.0F, 448.0F, -0.9F};
const Vec3 gauge_direct_position = {50.0F, 448.0F, -0.1F};
