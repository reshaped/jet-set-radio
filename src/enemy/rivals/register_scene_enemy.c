#include "collision/body_model.h"
#include "enemy/rivals/scene_trio.h"
#include "collision/motion_call.h"
#include "collision/segment_call.h"

#define OWNER(task) (TRIO(task)->enemy)

#ifdef __MWERKS__
/* pop the word push_points pushed. task/stack.h's pop_argument pins its pop in
 * place with .set noreorder. this one lets the pop move into a delay slot. the
 * image has it in the slot of the branch past the else arms */
static inline void pop_points(void)
{
    register int *sp;
    /* clang-format off */
    asm { MOV R15, sp }
    /* clang-format on */
    ++sp;
    /* clang-format off */
    asm { MOV sp, R15 }
    /* clang-format on */
}
#endif

void register_scene_enemy(Task *task)
{
    EnemyTask *enemy = OWNER(task);

    if (enemy->flags & (TRIO_CULLED | ENEMY_HIDDEN)) {
        TRIO(task)->hits = 0;
        TRIO(task)->body_hits = 0;
        return;
    }
    /* @bug both tests are of TRIO_LEAVE, so only a leaving trio registers the
     * ground probe. check_scene_enemy_hits also calls resolve_scene_enemy in
     * TRIO_WAIT_FOR_MOTION, which then finds no hits */
    if (TRIO(task)->state == TRIO_LEAVE || TRIO(task)->state == TRIO_LEAVE) {
        Vec3 start = enemy->position;
        Vec3 end = TRIO(task)->position;
        start.y += 3;
        end.y -= 1;
        REGISTER_LOCAL_SEGMENT(TRIO(task)->segment, LOCAL_POINT(start, 1),
                               LOCAL_POINT(end, 0), &TRIO(task)->hits, task->id,
                               99);
    }
    /* nothing writes the owner's distance, which stays 0 from its task's
     * creation. only the first arm runs */
    if (OWNER(task)->distance < 50) {
#ifdef __MWERKS__
        push_points(0);
        body_call()(TRIO(task)->body, TRIO(task)->pose, 0,
                    &TRIO(task)->body_hits, task->id);
        pop_points();
#else
        register_body_motion(TRIO(task)->body, TRIO(task)->pose, 0,
                             &TRIO(task)->body_hits, task->id, 0);
#endif
    } else if (OWNER(task)->distance < 70) {
        refresh_body_position(TRIO(task)->body);
    } else {
        TRIO(task)->body_hits = 0;
    }
}
