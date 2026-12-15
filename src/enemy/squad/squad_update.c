#include "enemy/enemy_tracking.h"
#include "draw/matrix.h"
#include "enemy/squad/squad_member.h"
#include "system/member_offset.h"
#include "stages/stage_targets.h"
#include "sound/playback.h"
#include "enemy/enemy_sound_slots.h"

#define MEMBER(task) ((SquadMember *)(task))
#define OWNER(task) (MEMBER(task)->group->owner)
#define TARGET(task) (OWNER(task)->group_target)

#pragma opt_common_subs off
#pragma opt_propagation off
void update_squad_member(Task *task)
{
    unsigned mask;

    if (MEMBER(task)->point.flags & ENEMY_DEPARTED) {
        return;
    }
    if (MEMBER(task)->sound) {
        if (MEMBER(task)->sound->finished) {
            delete_task(&MEMBER(task)->sound->task);
            MEMBER(task)->sound = 0;
        } else {
            position_effect(MEMBER(task)->sound, &MEMBER(task)->point.position);
        }
    }
    step_squad_member(MEMBER(task));
    if (MEMBER(task)->state != STANCE_TURN) {
        move_squad_member(MEMBER(task));
    }
    squad_states[MEMBER(task)->state](MEMBER(task));
    squad_substates[MEMBER(task)->substate](MEMBER(task));
    animate_squad_member(MEMBER(task));
    if (MEMBER(task)->part_motion) {
        offer_enemy_sound(&MEMBER(task)->point.position, ENEMY_SOUND_MEMBER);
    }

    njPushMatrixEx();
    njTranslateEx(&MEMBER(task)->point.position);
    rotate_y(MEMBER(task)->target_rotation.y);
    rotate_x(-MEMBER(task)->target_rotation.x);
    rotate_z(-MEMBER(task)->target_rotation.z);
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
    register_squad_member(MEMBER(task));

    mask = ENEMY_HIDDEN;
    if (!(MEMBER(task)->point.flags & mask)) {
        MEMBER(task)->point.flags &= ~STANCE_DRAW_TARGET;
        if (MEMBER(task)->state == STANCE_ENTER_TURN ||
            MEMBER(task)->state == STANCE_WAIT_FOR_TURN ||
            MEMBER(task)->state == STANCE_TURN) {
            unsigned offset = MEMBER_OFFSET(EnemyTask, group_target);
            TargetState *target = *(void **)((char *)OWNER(task) + offset);

            if (target && !target->completed) {
                transform_target(target);
                update_target_instance(TARGET(task), 0);
                MEMBER(task)->point.flags |= STANCE_DRAW_TARGET;
            }
        }
        {
            int type = OWNER(task)->type;
            if (type == ENEMY_ROCKET_ALT &&
                !(MEMBER(task)->point.flags & ENEMY_HIDDEN)) {
                add_enemy_point(&MEMBER(task)->point.position, type);
            }
        }
        if (!(MEMBER(task)->point.flags & ENEMY_WAIT_PATH)) {
            add_target_contact(&MEMBER(task)->point.position);
        }
    }
    njPopMatrixEx();
}
