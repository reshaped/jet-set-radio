#include "archives/buffers.h"
#include "stages/models.h"
#include "stages/draw.h"

#define LIST(offset) ((Placement **)(stage_buffer + STAGE1_OFFSET(offset)))
#define ROW(offset) ((Placement *)(stage_buffer + STAGE1_OFFSET(offset)))
#define MOTION(offset) ((Motion *)(stage_buffer + STAGE1_OFFSET(offset)))
#define KEYS(offset) ((KeyMotion *)(stage_buffer + STAGE1_OFFSET(offset)))

Placement **stage1_special = LIST(0x2c48a8);
Placement **stage1_single = LIST(0x2c4908);
Motion *stage1_motion_0 = MOTION(0x2bc224);
KeyMotion *stage1_track = KEYS(0x2bfe14);
KeyMotion *stage1_swing_0 = KEYS(0x2bd590);
KeyMotion *stage1_swing_1 = KEYS(0x2bd6ec);
KeyMotion *stage1_swing_2 = KEYS(0x2bd848);
KeyMotion *stage1_swing_3 = KEYS(0x2bd9a4);
KeyMotion *stage1_swing_4 = KEYS(0x2bdb00);
KeyMotion *stage1_swing_5 = KEYS(0x2bdc5c);
KeyMotion *stage1_swing_6 = KEYS(0x2bddb8);
KeyMotion *stage1_swing_7 = KEYS(0x2bdf14);
Motion *stage1_motion_1 = MOTION(0x2bc494);
KeyMotion *stage1_one_way_track = KEYS(0x2bdfd0);
KeyMotion *stage1_gate_second_track = KEYS(0x2bca4c);
KeyMotion *stage1_gate_first_track = KEYS(0x2bd008);
Motion *stage1_motion_2 = MOTION(0x2bd438);

/* a cell of groups 0, 2 and 4 holds a null-terminated list of pointers to
 * placements. a cell of groups 3 and 5 holds a placement row, which an index
 * below -1 ends. a cell without placements holds null */
Placement **stage1_group0_cells[63] = {
#include "content/stage1_group0_cells.inc"
};

Placement **stage1_group2_cells[63] = {
#include "content/stage1_group2_cells.inc"
};

Placement *stage1_group3_cells[63] = {
#include "content/stage1_group3_cells.inc"
};

StageObjectPlacement **stage1_group4_cells[63] = {
#include "content/stage1_group4_cells.inc"
};

Placement *stage1_group5_cells[63] = {
#include "content/stage1_group5_cells.inc"
};

int stage1_split_cells[STAGE1_SPLIT_CELL_COUNT] = {
    52,
    53,
    55,
    58,
};
Placement *stage1_split_a[STAGE1_SPLIT_CELL_COUNT] = {
    ROW(0x2c8a20),
    ROW(0x2c8afc),
    0,
    0,
};
Placement *stage1_split_b[STAGE1_SPLIT_CELL_COUNT] = {
    ROW(0x2c8aa4),
    ROW(0x2c8bac),
    ROW(0x2c8c04),
    ROW(0x2c8c5c),
};
