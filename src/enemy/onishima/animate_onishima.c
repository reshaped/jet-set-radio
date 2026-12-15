#include "enemy/onishima/onishima.h"

typedef Onishima AnimatedEnemy;
#define INPUT_MOTION(e) ((e)->base)
#define OUTPUT_POSE(e) ((e)->motion)
#define LAST_POSITION(e) ((e)->previous_position)
#define ANIMATION_STEPS onishima_motion_steps
#include "enemy/enemy_animation.inc"

void animate_onishima(Task *task)
{
    step_enemy_animation(ONISHIMA(task));
}
