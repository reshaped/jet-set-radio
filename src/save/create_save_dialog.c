#include "sound/music.h"
#include "vmu/vibration.h"
#include "save/scene.h"
#include "task/stack.h"

#ifdef __MWERKS__
/* create_save_dialog reads save_handlers as one array of callbacks. a
 * SaveHandlers holds HANDLER_CALLBACKS of them, each of 1 << CALLBACK_SHIFT
 * bytes. create_task takes its last STACK_ARGUMENTS arguments on the stack */
enum { HANDLER_CALLBACKS = 4, CALLBACK_SHIFT = 2, STACK_ARGUMENTS = 4 };

/* return flags through one MOV, which .set noreorder keeps where it stands.
 * create_save_dialog calls it between the multiply that makes first_callback
 * and the shift that makes offset. the original copies flags there */
static inline int save_flags(register int flags)
{
    register int result;
    /* clang-format off */
    asm {
        .set noreorder
        MOV flags, result
        .set reorder
    }
    /* clang-format on */
    return result;
}

/* create_task as create_save_dialog calls it, with only the four arguments
 * that R4 to R7 carry. create_save_dialog pushes the others itself, flags
 * first and destroy last */
typedef Task *(*CreateTaskCall)(Task *, TaskCallback, TaskCallback,
                                TaskCallback);

static inline CreateTaskCall create_task_call(void)
{
    register CreateTaskCall fn;
    /* clang-format off */
    asm {
        MOV.L create_task, R3
        MOV R3, fn
    }
    /* clang-format on */
    return fn;
}

static inline void pop_save_arguments(void)
{
    register unsigned *sp;
    /* clang-format off */
    asm { MOV R15, sp }
    /* clang-format on */
    sp += STACK_ARGUMENTS;
    /* clang-format off */
    asm {
        .set noreorder
        MOV sp, R15
        .set reorder
    }
    /* clang-format on */
}

/* a callback of save_handlers[0] or save_handlers[1]: offset is 0 or
 * sizeof(SaveHandlers) */
#define HANDLER(field)                                                         \
    ((TaskCallback) *                                                          \
     (SaveCallback *)((char *)&save_handlers[0].field + offset))
#endif

#ifdef NONMATCHING
static void update_save_cb(Task *task)
{
    update_save((SaveTask *)task);
}

static void draw_save_cb(Task *task)
{
    draw_save((SaveTask *)task);
}

static void init_save_cb(Task *task)
{
    init_save((SaveTask *)task);
}

static void destroy_save_cb(Task *task)
{
    destroy_save((SaveTask *)task);
}

static void update_load_cb(Task *task)
{
    update_load((SaveTask *)task);
}

static void draw_load_cb(Task *task)
{
    draw_load((SaveTask *)task);
}

static void init_load_cb(Task *task)
{
    init_load((SaveTask *)task);
}

static void destroy_load_cb(Task *task)
{
    destroy_load((SaveTask *)task);
}
#endif

/* create the save dialog for MODE_SAVE, and the load dialog for any other
 * mode. both take the task ID TASK_SAVE_DIALOG, which must be free */
Task *create_save_dialog(Task *parent, int mode)
{
#ifdef __MWERKS__
    Task *task;
    int offset;
    register int flags;
    int first_callback = (mode != MODE_SAVE) * HANDLER_CALLBACKS;
    flags = save_flags(0);
    offset = first_callback << CALLBACK_SHIFT;
    push_int_argument(flags);
    push_int_argument(TASK_SAVE_DIALOG);
    push_int_argument(sizeof(SaveTask));
    push_int_argument((int)HANDLER(destroy));
    task = create_task_call()(parent, HANDLER(update), HANDLER(draw),
                              HANDLER(init));
    pop_save_arguments();
#elif defined(NONMATCHING)
    Task *task = mode ? create_task(parent, update_load_cb, draw_load_cb,
                                    init_load_cb, destroy_load_cb,
                                    sizeof(SaveTask), TASK_SAVE_DIALOG, 0)
                      : create_task(parent, update_save_cb, draw_save_cb,
                                    init_save_cb, destroy_save_cb,
                                    sizeof(SaveTask), TASK_SAVE_DIALOG, 0);
#else
    int i = mode != MODE_SAVE;
    Task *task = create_task(parent, (TaskCallback)save_handlers[i].update,
                             (TaskCallback)save_handlers[i].draw,
                             (TaskCallback)save_handlers[i].init,
                             (TaskCallback)save_handlers[i].destroy,
                             sizeof(SaveTask), TASK_SAVE_DIALOG, 0);
#endif
    select_card_music();
    stop_vibration();
    return task;
}
