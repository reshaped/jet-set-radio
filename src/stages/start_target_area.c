#include "task/create_call.h"
#include "stages/stage_targets.h"

/* the original indexes each per-area array by one byte offset, so AREA_SLOT
 * is targets->area[area] spelled that way */
#define AREA_SLOT (*(TargetArea **)((char *)targets->area + offset))

/* the object at byte offset entry of list */
#ifdef __MWERKS__
static inline StageObject *stage_object_at(register StageObject **list,
                                           register unsigned entry)
{
    register StageObject *object;
    /* clang-format off */
    asm {
        MOV entry, R0
        MOV.L @(R0,list), object
    }
    /* clang-format on */
    return object;
}

/* create_target pushes this many of the task factory's arguments, and
 * restore_args drops them */
#define FACTORY_STACK_WORDS 5

static inline void restore_args(void)
{
    register int *sp;
    /* clang-format off */
    asm { MOV R15, sp }
    /* clang-format on */
    sp += FACTORY_STACK_WORDS;
    /* clang-format off */
    asm { MOV sp, R15 }
    /* clang-format on */
}
#else
static inline StageObject *stage_object_at(StageObject **list, unsigned entry)
{
    return list[entry / sizeof(*list)];
}
#endif

static inline StageTarget *create_target(TargetParent *targets, unsigned offset,
                                         TaskInit callback, int id,
                                         StageObject *object)
{
#ifdef __MWERKS__
    Task *owner;
    register Task *created;
    TaskInit init;
    TaskCallback draw, update;

    push_int_argument(TASK_WHEN_BUSY);
    push_int_argument((int)object);
    push_int_argument(id);
    push_int_argument(sizeof(StageTarget));
    push_int_argument((int)destroy_stage_target);
    owner = &AREA_SLOT->task;
    init = callback;
    draw = draw_stage_target;
    update = update_stage_target;
    created = task_factory()(owner, update, draw, init);
    restore_args();
    /* the original moves the new task through R0 and back */
    /* clang-format off */
    asm {
        .set noreorder
        MOV created, R0
        MOV R0, created
        .set reorder
    }
    /* clang-format on */
    return (StageTarget *)created;
#else
    return (StageTarget *)create_task_with_arg(
        &AREA_SLOT->task, update_stage_target, draw_stage_target, callback,
        destroy_stage_target, sizeof(StageTarget), id, object, TASK_WHEN_BUSY);
#endif
}

void start_target_area(Task *parent, StageObject ***objects,
                       int **required_lists, int **excluded_lists,
                       unsigned area)
{
    TargetParent *targets;
    StageObject **list;
    StageObject *object;
    StageTarget *target;
    int *required, *excluded;
    int total, id, i, kind;
    int needed = 0;
    unsigned entry, offset;

#ifdef NONMATCHING
    if (area >= TARGET_AREA_COUNT) {
        return;
    }
#endif
    if (!objects) {
        return;
    }
    offset = area * sizeof(*objects);
#ifdef NONMATCHING
    list = objects[area];
    required = required_lists ? required_lists[area] : 0;
    excluded = excluded_lists ? excluded_lists[area] : 0;
#else
    list = *(StageObject ***)((char *)objects + offset);
    required = required_lists ? *(int **)((char *)required_lists + offset) : 0;
    excluded = excluded_lists ? *(int **)((char *)excluded_lists + offset) : 0;
#endif
    if (!list) {
        return;
    }
    total = count_targets(list);
    if (!total) {
        return;
    }
    targets = (TargetParent *)find_task(TASK_TARGETS);
    if (!targets) {
        return;
    }

    if (!AREA_SLOT) {
        id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
        if (id >= 0) {
            AREA_SLOT = (TargetArea *)create_task(
                &targets->task, update_target_area, 0, init_target_area,
                destroy_target_area, sizeof(TargetArea), id, 0);
        }
    }
    if (!AREA_SLOT) {
        return;
    }

    for (entry = i = 0; (object = stage_object_at(list, entry)) != 0;
         entry += sizeof(*list), ++i) {
        kind = target_class(i, required, excluded);
        if (kind == TARGET_EXCLUDED) {
            continue;
        }
        id = reserve_task_id(TASK_SHARED_FIRST, TASK_SHARED_LAST);
        if (id < 0) {
            continue;
        }
        if (use_alternate_target(area, i)) {
            target = create_target(targets, offset, init_alternate_target, id,
                                   object);
        } else {
            target =
                create_target(targets, offset, init_stage_target, id, object);
        }
        /* @bug where the object's task can't be created, the original writes
         * through the null task */
#ifdef NONMATCHING
        if (!target || !target->state) {
            continue;
        }
#endif
        target->index = i;
        target->required = 0;
        if (kind == TARGET_REQUIRED) {
            target->required = 1;
            ++needed;
        }
    }
    AREA_SLOT->objects = list;
    AREA_SLOT->required = required;
    AREA_SLOT->count = total;
    AREA_SLOT->required_count = needed;
    AREA_SLOT->completed = 0;
    AREA_SLOT->required_completed = 0;
    AREA_SLOT->complete = !needed;
}
