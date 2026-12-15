#include "stages/place56.h"
#define CELL_COUNT STAGE6_CELL_COUNT
#define OBJECT(name) stage6_group5_##name
#define change_objects change_stage6_objects
#define enter_cell enter_stage6_cell
#define leave_cell leave_stage6_cell
#define spawn_npc_group spawn_stage6_npc_group
#define delete_npc_group delete_stage6_npc_group
#define spawn_placements spawn_stage6_group3
#define delete_placements delete_stage6_group3
#define spawn_objects spawn_stage6_group5
#define delete_objects delete_stage6_group5
#define clear_objects clear_stage6_group5
#include "stages/load56.h"
