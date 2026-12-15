#include "enemy/squad/enemy_squads.h"
#include "enemy/rates.h"

TaskCallback killer_motion_steps[] = {SQUAD_MOTION_STEPS};

static SquadOffsets close_offsets = CLOSE_SQUAD_OFFSETS;
Vec3 *killer_formations[] = SQUAD_ROWS(close_offsets);
EnemyMovement killer_movement = {
    FRAMES(900), FRAMES(105), FRAMES(150), KMH(25), KMH(27), KMH(3),
    KMH(1.67),   KMH(1),      40,          20,      20,      10,
    3,           5,           100,         300,     600,     KMH(1),
    KMH(30),     80,          FRAMES(24),  0x1555,  0x038e,  0};
EnemyTiming killer_timing = {FRAMES(105), FRAMES(90), FRAMES(300), 200.0F, 0};
TaskCallback killer_actions[] = {SQUAD_ACTIONS, 0};
