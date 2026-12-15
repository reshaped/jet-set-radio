#include <assert.h>
#include "enemy/helicopter/effect.h"
#include "collision/body_model.h"

static HelicopterEffect effect;
static int calls;

void register_body_motion(CollisionBody *body, Motion *motion, float frame,
                          Hit **hits, int id, Vec3 *points)
{
    assert(body == effect.body && hits == &effect.body_hits && id == 77);
    assert(!motion && !points && frame == 0.0F);
    ++calls;
}

int main(void)
{
    static CollisionBody body;
    effect.task.id = 77;
    effect.body = &body;
    /* each state before HELICOPTER_EFFECT_EXPIRE registers the body. a state
     * of 0xffff reads as 65535, not -1, so it registers nothing */
    for (effect.state = HELICOPTER_EFFECT_START;
         effect.state <= HELICOPTER_EFFECT_EXPIRE; ++effect.state) {
        register_helicopter_effect(&effect);
    }
    assert(calls == 3);
    effect.state = 0xffff;
    register_helicopter_effect(&effect);
    assert(calls == 3);
    return 0;
}
