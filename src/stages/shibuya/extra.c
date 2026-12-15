#include "archives/buffers.h"
#include "stages/models.h"

#define COLLISIONMODEL(offset) ((CollisionModel *)(stage_buffer + (offset)))

CollisionModel *stage1_extra_collision[41] = {
    COLLISIONMODEL(0x1e6e18),
    COLLISIONMODEL(0x1e7138),
    COLLISIONMODEL(0x1e7274),
    COLLISIONMODEL(0x1e73b4),
    COLLISIONMODEL(0x1e74a4),
    COLLISIONMODEL(0x1e6af8),
    COLLISIONMODEL(0x1e7594),
    COLLISIONMODEL(0x1e7678),
    COLLISIONMODEL(0x1e7740),
    COLLISIONMODEL(0x1e78f0),
    COLLISIONMODEL(0x1e7b90),
    COLLISIONMODEL(0x1e7a5c),
    COLLISIONMODEL(0x1e7c58),
    COLLISIONMODEL(0x1e7d20),
    COLLISIONMODEL(0x1e7de8),
    COLLISIONMODEL(0x1e7eb0),
    COLLISIONMODEL(0x1e7f78),
    COLLISIONMODEL(0x1e8040),
    COLLISIONMODEL(0x1e8108),
    COLLISIONMODEL(0x1e81d0),
    COLLISIONMODEL(0x1e8298),
    COLLISIONMODEL(0x1e8344),
    COLLISIONMODEL(0x1e83f0),
    COLLISIONMODEL(0x1e849c),
    COLLISIONMODEL(0x1e8548),
    COLLISIONMODEL(0x1e8650),
    COLLISIONMODEL(0x1e86fc),
    COLLISIONMODEL(0x1e87e0),
    COLLISIONMODEL(0x1e888c),
    COLLISIONMODEL(0x1e8938),
    COLLISIONMODEL(0x1e8a6c),
    COLLISIONMODEL(0x1e8e20),
    COLLISIONMODEL(0x1e91d4),
    COLLISIONMODEL(0x1e9600),
    COLLISIONMODEL(0x1e9758),
/* only the Japanese and European releases hold these three models. the last
 * three entries are null in every release */
#if defined(JGR_EU) || defined(JGR_JP)
    COLLISIONMODEL(0x1e9804),
    COLLISIONMODEL(0x1e992c),
    COLLISIONMODEL(0x1e9a1c),
#else
    0,
    0,
    0,
#endif
    0,
    0,
    0,
};
