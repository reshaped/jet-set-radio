/* set the alignment before the header first declares graffiti_screen */
#pragma aligndata8(graffiti_screen)
#include "editor/editor_save.h"
#include "stages/stage_motion_start.h"

StageMotionStart stage_motion_starts[8] = {
    {BENTEN_UPPER_POS_X, 407.0F}, {BENTEN_UPPER_NEG_X, 60.0F},
    {BENTEN_UPPER_NEG_X, 0.0F},   {BENTEN_UPPER_POS_X, 445.0F},
    {BENTEN_UPPER_POS_X, 233.0F}, {BENTEN_UPPER_NEG_X, 60.0F},
    {BENTEN_LOWER_POS_X, 0.0F},   {BENTEN_LOWER_NEG_X, 0.0F},
};
signed char stage_motion_active[BENTEN_TRACK_COUNT] = {0};
Task *stage_motion_tasks[BENTEN_TRACK_COUNT] = {0};

RenderScreen graffiti_screen = {500.0F, 640.0F, 480.0F, 320.0F, 240.0F};

GraffitiSizes graffiti_mask_bytes = {{2048, 4096, 8192}};
GraffitiSizes graffiti_save_bytes = {{8192, 16384, 32768}};
GraffitiSizes graffiti_size_ids = {{0, 1, 2}};
