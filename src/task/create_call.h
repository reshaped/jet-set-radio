#ifndef JGR_TASK_CREATE_CALL_H
#define JGR_TASK_CREATE_CALL_H

#ifdef __MWERKS__
#include "task/stack.h"
#include "task/task.h"
/* CodeWarrior inlines calls up to eight deep from here. the helpers' hand
 * pushes and pops then land in the caller's own code */
#pragma inline_depth(8)

/* how many arguments START_TASK_WITH_ARG pushes before its call */
enum { TASK_PUSHED_ARGS = 5 };

/* create_task_with_arg as START_TASK_WITH_ARG calls it: with its four
 * register arguments, the other five already pushed */
typedef Task *(*TaskFactory)(Task *, TaskCallback, TaskCallback, TaskInit);

static inline TaskFactory task_factory(void)
{
    register TaskFactory fn;
    /* clang-format off */
    asm { MOV.L create_task_with_arg, fn }
    /* clang-format on */
    return fn;
}

static inline void pop_task_arguments(void)
{
    register unsigned *sp;
    /* clang-format off */
    asm { MOV R15, sp }
    /* clang-format on */
    sp += TASK_PUSHED_ARGS;
    /* clang-format off */
    asm {
        .set noreorder
        MOV sp, R15
        .set reorder
    }
    /* clang-format on */
}

/* the address of a caller's local, for START_TASK_WITH_ARG's arg. the
 * macro takes it after one push, of flags, so this adds a word back */
#define TASK_LOCAL_ARG(value) ((char *)&(value) + sizeof(unsigned))

/* create_task_with_arg, with its five stack arguments pushed by hand. take
 * a local's address for arg with TASK_LOCAL_ARG. make any call to a function
 * that isn't inline before the macro, and pass its result */
#define START_TASK_WITH_ARG(parent, update, draw, init, finish, size, id, arg, \
                            flags)                                             \
    do {                                                                       \
        TaskInit init_fn;                                                      \
        TaskCallback draw_fn, update_fn;                                       \
        push_int_argument(flags);                                              \
        push_int_argument((int)(arg));                                         \
        push_int_argument(id);                                                 \
        push_int_argument(size);                                               \
        push_int_argument((int)(finish));                                      \
        init_fn = (init);                                                      \
        draw_fn = (draw);                                                      \
        update_fn = (update);                                                  \
        task_factory()(parent, update_fn, draw_fn, init_fn);                   \
        pop_task_arguments();                                                  \
    } while (0)
#else
#define TASK_LOCAL_ARG(value) (&(value))
#define START_TASK_WITH_ARG create_task_with_arg
#endif

#endif
