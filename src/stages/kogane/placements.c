#include "archives/buffers.h"
#include "stages/models.h"
#include "stages/kogane/cells.h"

void *stage2_special_collision = stage_buffer + 0x21f0fc;
CameraMap *stage2_camera = (CameraMap *)(stage_buffer + 0x2372d4);
EffectMap *stage2_volumes_map = (EffectMap *)(stage_buffer + 0x22c0dc);
StageObject ***stage2_object_lists = (StageObject ***)(stage_buffer + 0x29b4c8);

#define MODEL(offset) ((Model *)(stage_buffer + (offset)))
#define MOTION(offset) ((Motion *)(stage_buffer + (offset)))
#define TEX(id) (&stage2_textures.set_##id.list)
#define SCALED(offset) ((ScaledPlacement *)(stage_buffer + (offset)))
#define ROW(offset) ((Stage2Placement *)(stage_buffer + (offset)))

Model *stage2_backdrop_a = MODEL(0x193a10);
Model *stage2_backdrop_b = MODEL(0x193634);
Model *stage2_backdrop_c = MODEL(0x193454);
TextureList *stage2_backdrop_b_texture = TEX(756);
TextureList *stage2_backdrop_c_texture = TEX(755);

ScaledPlacement *stage2_special = SCALED(0x265a88);
Model *stage2_object_model_a = MODEL(0x07b12c);
TextureList *stage2_object_texture_a = TEX(195);
Model *stage2_object_model_b = MODEL(0x07b250);
TextureList *stage2_object_texture_b = TEX(196);

Motion *stage2_motion_0 = MOTION(0x2604e4);
Motion *stage2_motion_1 = MOTION(0x2614a0);
Motion *stage2_motion_2 = MOTION(0x260638);
Motion *stage2_motion_3 = MOTION(0x2615e4);
Motion *stage2_motion_4 = MOTION(0x2617d0);
Motion *stage2_motion_5 = MOTION(0x2619d4);
Motion *stage2_motion_6 = MOTION(0x26187c);
Motion *stage2_motion_7 = MOTION(0x261928);
Motion *stage2_motion_8 = MOTION(0x265900);
Motion *stage2_motion_9 = MOTION(0x264c20);
Motion *stage2_motion_10 = MOTION(0x265a80);
KeyMotion *stage2_track = (KeyMotion *)(stage_buffer + 0x25b350);

ScaledPlacement *stage2_group0_cells[STAGE2_CELL_COUNT] = {
#include "content/stage2_group0_cells.inc"
};

Stage2Placement *stage2_group1_cells[STAGE2_CELL_COUNT] = {
#include "content/stage2_group1_cells.inc"
};

ScaledPlacement *stage2_group2_cells[STAGE2_CELL_COUNT] = {
#include "content/stage2_group2_cells.inc"
};

Stage2Placement *stage2_group3_cells[STAGE2_CELL_COUNT] = {
#include "content/stage2_group3_cells.inc"
};

Stage2Placement *stage2_group4_cells[STAGE2_CELL_COUNT] = {
#include "content/stage2_group4_cells.inc"
};

int stage2_split_cells[STAGE2_SPLIT_CELL_COUNT] = {22, 37, 54, 55, 63, 66, 111};

ScaledPlacement *stage2_split_group2_a[STAGE2_SPLIT_CELL_COUNT] = {
    SCALED(0x2722bc), SCALED(0x27335c), 0, SCALED(0x273c1c),
    SCALED(0x27407c), SCALED(0x274a1c), 0,
};

ScaledPlacement *stage2_split_group2_b[STAGE2_SPLIT_CELL_COUNT] = {
    SCALED(0x27247c), SCALED(0x273474), SCALED(0x273bac), SCALED(0x273c1c),
    SCALED(0x27431c), SCALED(0x2752a4), SCALED(0x2789fc),
};

Stage2Placement *stage2_split_group3_a[STAGE2_SPLIT_CELL_COUNT] = {
    ROW(0x27a6f4), 0, 0, ROW(0x27d0e4), ROW(0x27ee48), 0, 0,
};

Stage2Placement *stage2_split_group3_b[STAGE2_SPLIT_CELL_COUNT] = {
    ROW(0x27a988), 0, 0, ROW(0x27d0e4), ROW(0x27ee48), 0, 0,
};
