#include "archives/buffers.h"
#include "stages/benten/overrides.h"

#define ROW(offset) ((Stage3Placement *)(stage_buffer + STAGE3_OFFSET(offset)))

CellOverride stage3_cell_overrides[STAGE3_OVERRIDE_COUNT] = {
    {0, 5, ROW(0x280794), ROW(0x2804bc)},
    {0, 39, ROW(0x2810c4), ROW(0x280f74)},
    {0, 11, ROW(0x284314), ROW(0x283e0c)},
    {0, 13, ROW(0x28522c), ROW(0x28488c)},
    {0, 22, ROW(0x289164), ROW(0x2889f4)},
    {0, 23, ROW(0x28a07c), ROW(0x28990c)},
};
