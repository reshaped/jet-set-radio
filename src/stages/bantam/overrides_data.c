#include "archives/buffers.h"
#include "menu/garage_assets.h"
#include "stages/models.h"
#include "stages/bantam/overrides.h"

/* the translation and scale garage_music.c draws its model under. the
 * program's data holds them among Bantam Street's */
Vec3 garage_music_translation = {0.0F, 0.0F, -45.0F};
Vec3 garage_music_scale = {1.0F, 1.0F, 1.0F};

#define ROW(offset) ((TaskPlacement *)(stage_buffer + (offset)))

CellOverride stage5_cell_overrides[STAGE5_OVERRIDE_COUNT] = {
    {0, 20, ROW(0x14c818), ROW(0x14c3f0)},
    {0, 23, ROW(0x14cdc8), ROW(0x14cce8)},
    {0, 29, ROW(0x14d880), ROW(0x14d570)},
    {0, 41, ROW(0x14e178), ROW(0x14e060)},
};

PaddedAxis stage5_gate_axis = {{0.0F, 0.0F, 1.0F}, 0};
PaddedAxis stage5_barrier_axis = {{0.0F, 0.0F, 1.0F}, 0};
PaddedAxis stage5_swing_update_axis = {{0.0F, 0.0F, 1.0F}, 0};
