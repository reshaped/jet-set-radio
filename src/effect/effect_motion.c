#include "timing.h"
#include "effect/effect_motion.h"

int effect_position_key(KeyMotion *motion, unsigned index, Vec3 *out)
{
    ScaleTrack *track = motion->tracks;
    VectorKey *keys = track->positions;
    unsigned count = track->position_count;
    if (!keys || index >= count) {
        return 0;
    }
    out->x = keys[index].value.x;
    out->y = keys[index].value.y;
    out->z = keys[index].value.z;
    return 1;
}

int clear_effect_motion(EffectMotion *motion)
{
    if (!motion) {
        return 0;
    }
    motion->force.x = 0;
    motion->force.y = 0;
    motion->force.z = 0;
    motion->acceleration.x = 0;
    motion->acceleration.y = 0;
    motion->acceleration.z = 0;
    motion->velocity.x = 0;
    motion->velocity.y = 0;
    motion->velocity.z = 0;
    motion->position.x = 0;
    motion->position.y = 0;
    motion->position.z = 0;
    return 1;
}

void effect_spring_force(Vec3 *out, Vec3 *target, EffectMotion *motion,
                         float stiffness)
{
    float x = motion->position.x - target->x;
    float y = motion->position.y - target->y;
    float z = motion->position.z - target->z;
    out->x = x * -stiffness;
    out->y = y * -stiffness;
    out->z = z * -stiffness;
}

void add_effect_force(EffectMotion *motion, Vec3 *force)
{
    motion->force.x += force->x;
    motion->force.y += force->y;
    motion->force.z += force->z;
}

void advance_effect_motion(EffectMotion *motion)
{
    motion->acceleration.x = motion->force.x;
    motion->acceleration.y = motion->force.y;
    motion->acceleration.z = motion->force.z;
    motion->acceleration.x /= GAME_TICKS_PER_SECOND;
    motion->acceleration.y /= GAME_TICKS_PER_SECOND;
    motion->acceleration.z /= GAME_TICKS_PER_SECOND;
    motion->velocity.x += motion->acceleration.x;
    motion->velocity.y += motion->acceleration.y;
    motion->velocity.z += motion->acceleration.z;
    motion->position.x += motion->velocity.x;
    motion->position.y += motion->velocity.y;
    motion->position.z += motion->velocity.z;
    motion->force.x = 0;
    motion->force.y = 0;
    motion->force.z = 0;
    motion->acceleration.x = 0;
    motion->acceleration.y = 0;
    motion->acceleration.z = 0;
}
