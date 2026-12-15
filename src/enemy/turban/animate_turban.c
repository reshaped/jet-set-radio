#include "enemy/turban/turban.h"

typedef Turban AnimatedEnemy;
#define INPUT_MOTION(e) ((e)->motion)
#define OUTPUT_POSE(e) ((e)->pose)
#define LAST_POSITION(e) ((e)->previous_position)
#define ANIMATION_STEPS turban_motion_steps
#include "enemy/enemy_animation.inc"

void animate_turban(Turban *enemy)
{
    step_enemy_animation(enemy);
}
