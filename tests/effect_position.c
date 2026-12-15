#include <assert.h>
#include <math.h>
#include "sound/playback.h"
#include "motion/angles.h"

static EffectsTask audio;
static int direction, queries, angles;

Task *find_task(int id)
{
    assert(id == EFFECTS_TASK);
    ++queries;
    return &audio.task;
}

float njSqrt(float value)
{
    return sqrtf(value);
}

int game_angle(float x, float z)
{
    assert(x == 3 && z == -4);
    ++angles;
    return direction;
}

int main(void)
{
    SoundEffect effect = {0};
    Vec3 position = {7, 15, 2};
    EffectPosition *current = &effect.current;

    position_effect(0, &position);
    assert(queries == 1 && !angles);

    current->position = (Vec3){5, 12, 8};
    current->speed = 9;
    audio.listener.position = (Vec3){4, 3, 6};
    audio.listener.angle = 64;
    /* position_effect adds a full turn to a negative angle */
    direction = -1;
    position_effect(&effect, &position);
    assert(effect.previous.speed == 9 && effect.previous.position.y == 12);
    assert(current->velocity.x == 2 && current->velocity.y == 3 &&
           current->velocity.z == -6);
    assert(current->speed == 7);
    assert(current->delta.x == 3 && current->delta.y == 12 &&
           current->delta.z == -4);
    assert(current->distance == 13 && current->horizontal == 5);
    assert(current->angle == ANGLE_FULL_TURN - 1 &&
           current->separation == ANGLE_FULL_TURN - 1 - 64 &&
           current->pan_sign == -1);

    direction = 20;
    position_effect(&effect, 0);
    assert(effect.previous.speed == 7 &&
           effect.previous.angle == ANGLE_FULL_TURN - 1);
    assert(!current->speed && current->distance == 13);
    assert(current->angle == 20 && current->separation == 44 &&
           current->pan_sign == 1);

    direction = audio.listener.angle;
    position_effect(&effect, 0);
    assert(!current->separation && !current->pan_sign);
    assert(queries == 4 && angles == 3);
    return 0;
}
