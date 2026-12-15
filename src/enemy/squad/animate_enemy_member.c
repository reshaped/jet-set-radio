#include "enemy/squad/enemy_member.h"
#include "motion/stack.h"

DEFINE_MOTION_FRAME(overlay_frame, EnemyMember, overlay_frame)

void animate_enemy_member(Task *task)
{
    Motion *motion;

    if (MEMBER(task)->point.flags & (ENEMY_DEPARTED | ENEMY_HIDDEN)) {
        return;
    }
    if (MEMBER(task)->animation != MEMBER(task)->previous_animation) {
        MEMBER(task)->started = 0;
        MEMBER(task)->previous_animation = MEMBER(task)->animation;
        MEMBER(task)->overlay = 0;
        MEMBER(task)->frame = MEMBER(task)->blend_frame = 0;
        MEMBER(task)->overlay = MEMBER(task)->blend = 0;
    }
    MEMBER(task)->animations[MEMBER(task)->animation](task);
    /* a member the last draw culled keeps its old pose. ENEMY_FLAME squads
     * pose anyway, for the joint that places their flame stream.
     * ENEMY_FLAME_ALT squads use the same joint, but don't pose while culled */
    if ((MEMBER(task)->point.flags & MEMBER_CULLED) &&
        MEMBER(task)->group->enemy->type != ENEMY_FLAME) {
        return;
    }

    if (MEMBER(task)->blend) {
#ifdef __MWERKS__
        push_motion(MEMBER(task)->blend);
        mix_call()(MEMBER(task)->model, MEMBER(task)->motion, 0,
                   MEMBER(task)->base, MEMBER(task)->frame,
                   MEMBER(task)->blend_frame, MEMBER(task)->weight);
        pop_motion();
#else
        bake_mix(MEMBER(task)->model, MEMBER(task)->motion, 0,
                 MEMBER(task)->base, MEMBER(task)->frame, MEMBER(task)->blend,
                 MEMBER(task)->blend_frame, MEMBER(task)->weight);
#endif
    } else {
        copy_motion_frame(MEMBER(task)->model, MEMBER(task)->motion, 0,
                          MEMBER(task)->base, MEMBER(task)->frame);
    }
    if (MEMBER(task)->overlay) {
        motion = MEMBER(task)->motion;
#ifdef __MWERKS__
        push_motion(MEMBER(task)->overlay);
        layer_call()(MEMBER(task)->model, motion, 0, motion, 0,
                     overlay_frame(MEMBER(task)));
        pop_motion();
#else
        bake_layers(MEMBER(task)->model, motion, 0, motion, 0,
                    MEMBER(task)->overlay, MEMBER(task)->overlay_frame);
#endif
    }
}
