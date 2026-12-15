#ifndef JGR_PROP_RETURN_H
#define JGR_PROP_RETURN_H

#include "player/player.h"
#include "stages/prop_direction.h"

/* a held prop starts back once the skater is more than 100 units away */
#define PROP_RETURN_DISTANCE_SQ 10000.0F

static inline void check_prop_return(Vec3 *position, int *state)
{
    Player *player = (Player *)find_task(TASK_PLAYER);
    if (player) {
        float z = player->position.z - position->z;
        float x = player->position.x - position->x;
        float y = player->position.y - position->y;
        if (x * x + y * y + z * z > PROP_RETURN_DISTANCE_SQ) {
            *state = TRIGGER_REVERSE;
        }
    }
}

static inline void prop_collision_scale(Vec3 *scale, Vec3 *magnitude)
{
    magnitude->x = fabsf(scale->x);
    magnitude->y = fabsf(scale->y);
    magnitude->z = fabsf(scale->z);
    njScaleEx(magnitude);
}

static inline void reverse_prop(float *frame, int *state)
{
    *frame -= MOTION_STEP;
    if (*frame <= 0.0F) {
        *frame = 0;
        *state = TRIGGER_IDLE;
    }
}

#endif
