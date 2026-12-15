/* EnemyParent.slots holds each area's task, made when the area's first wave
 * starts. each wave an area event starts gets a task of its own under its
 * area's. the event keeps that task in data.task. the wave's enemy groups
 * are the task's children */
#include "object/area_wave.h"

#define WAVE_SLOT(owner, offset)                                               \
    (*(Task **)((char *)&(owner)->slots + (offset)))

/* CodeWarrior's arm reads and writes owner->slots through @(R0,R2), with
 * the byte offset in R0 */
#ifdef __MWERKS__
static inline Task *get_slot(register EnemyParent *owner,
                             register unsigned offset)
{
    register Task *slot;
    register Task **slots = owner->slots;
    /* clang-format off */
    asm {
        MOV slots, R2
        MOV offset, R0
        MOV.L @(R0,R2), slot
    }
    /* clang-format on */
    return slot;
}

static inline void set_slot(register EnemyParent *owner,
                            register unsigned offset, register Task *slot)
{
    register Task **slots = owner->slots;
    /* clang-format off */
    asm {
        MOV slots, R2
        MOV offset, R0
        MOV slot, R3
        MOV.L R3, @(R0,R2)
    }
    /* clang-format on */
}
#else
#define get_slot(owner, offset) WAVE_SLOT(owner, offset)
#define set_slot(owner, offset, slot) (get_slot(owner, offset) = (slot))
#endif

#define CREATE_WAVE_TASK(parent, id)                                           \
    create_task((parent), enemy_wave_slot_update, 0, enemy_wave_slot_init,     \
                enemy_wave_slot_destroy, sizeof(Task), (id), 0)

void start_enemy_wave(Task *parent, AreaEvent *event, int area)
{
    EnemyParent *owner = (EnemyParent *)find_task(TASK_ENEMY_PARENT);
    (void)parent;
    if (owner) {
        int id;
        unsigned offset = area * sizeof(Task *);
#ifdef NONMATCHING
        if ((unsigned)area >= sizeof(owner->slots) / sizeof(owner->slots[0])) {
            return;
        }
#endif

        if (!get_slot(owner, offset)) {
            id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
            if (id >= 0) {
                set_slot(owner, offset, CREATE_WAVE_TASK(&owner->task, id));
            }
        }
        if (!event->data.task && get_slot(owner, offset)) {
            id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
            if (id >= 0) {
                event->data.task =
                    CREATE_WAVE_TASK(WAVE_SLOT(owner, offset), id);
                if (event->data.task) {
                    spawn_enemy_wave(event->data.task, area, event->value);
                }
            }
        }
    }
}
