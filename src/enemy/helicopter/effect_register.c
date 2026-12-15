#include "enemy/helicopter/effect.h"
#include "collision/body_model.h"

void register_helicopter_effect(HelicopterEffect *e)
{
#ifdef __MWERKS__
    /* this arm builds the original's code: it zero-extends state through
     * R2 */
    register unsigned short raw_state = e->state;
    register int state;
    /* clang-format off */
    asm {
        MOV raw_state, R2
        EXTU.W R2, R2
        MOV R2, state
    }
/* clang-format on */
#else
    int state = e->state;
#endif

    if (state < HELICOPTER_EFFECT_EXPIRE)
    {
        register_body_motion(e->body, 0, 0, &e->body_hits, e->task.id, 0);
    }
}
