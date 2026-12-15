#include "stages/place56.h"
#define CELL_COUNT STAGE5_CELL_COUNT
#define OBJECT(name) stage5_group6_##name
#define change_objects change_stage5_objects
#define enter_cell enter_stage5_cell
#define leave_cell leave_stage5_cell
#define spawn_npc_group spawn_stage5_npc_group
#define delete_npc_group delete_stage5_npc_group
#define spawn_placements spawn_stage5_group4
#define delete_placements delete_stage5_group4
#define spawn_objects spawn_stage5_group6
#define delete_objects delete_stage5_group6
#define clear_objects clear_stage5_group6
#include "stages/load56.h"
