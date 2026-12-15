#include "collision/motion_call.h"
#include "enemy/squad/member_effect.h"

/* the effect stops colliding once member_effect_advance has faded
 * color.alpha to this */
#define FADED_ALPHA (-0.3F)

void register_member_effect(Task *task)
{
    MemberEffect *effect = EFFECT(task);
    Motion *overlay;

    if (effect->color.alpha > FADED_ALPHA && (overlay = effect->overlay)) {
        REGISTER_MOTION(body_call, effect->body, overlay, effect->overlay_frame,
                        &effect->body_hits, task->id);
    }
}
