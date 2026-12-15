/* fiber servers: cooperative fibers on their own stacks, switched by setjmp
 * and longjmp */
#include <machine.h>
#include <rfiber.h>
#include <setjmp.h>
#include <sg_xpt.h>
#include <string.h>

#define SERVERS 2
/* fiber slots per server */
#define FIBERS 10
/* rfCreateFiber takes a stack's size in bytes, and keeps it in words */
#define WORD_SIZE 4

/* a fiber's state. FIBER_FREE is 0: memset frees every slot, and a slot is
 * in use where its state is nonzero */
enum { FIBER_FREE, FIBER_READY, FIBER_KILLED, FIBER_ENDED };

/* the words of a jmp_buf that hold R15, the stack pointer, and PR, the
 * address longjmp returns to */
#define JMP_SP 0
#define JMP_PR 2
#ifdef NONMATCHING
#define JMP_FPSCR 37
#define FPSCR_FR 0x200000
#endif

/* rfSleepFiber's wake_tick for a fiber that sleeps until rfWakeupFiber. the
 * server's tick reaches it only after 0x7fffffff ticks */
#define WAKE_NEVER 0x7fffffff

/* the FPSCR rfExecFiberServer's pass runs under: DN alone, with every other
 * field 0. a fiber's turn runs under the FPSCR in its context */
#define PASS_FPSCR FPSCR_DN

/* a saved context. setjmp fills its first 38 words, as it fills a jmp_buf.
 * the rest is room */
typedef int rf_context[64];

struct rf_fiber {
    void *stack;
    Uint32 stack_words;
    Sint32 unk_08;
    Sint32 state;
    /* rfKillFiberLevel kills the ready fibers at or below a level.
     * rfCreateFiber sets 0, and nothing else sets a level */
    Sint32 level;
    /* the server tick from which the fiber may run again */
    Uint32 wake_tick;
    rf_context context;
    /* fiber_free calls it, unless it is null. rfCreateFiber sets it to null,
     * and nothing else sets it */
    void (*on_free)(void);
    Sint32 unk_11c;
    Sint32 unk_120;
};

struct rf_server {
    Sint32 used;
    /* the context rfExecFiberServer saves as a pass starts. rfSleepFiber
     * resumes it to end a fiber's turn */
    rf_context scheduler;
    /* a context rfCreateServer saves. rfCreateFiber copies it into a new
     * fiber's context, and then overwrites every word of the copy. in the
     * port it stays zero, and nothing reads it */
    rf_context initial;
    Uint32 tick;
    Sint32 fiber_max;
    /* fiber_free takes one off. only the port's rfCreateFiber adds one */
    Sint32 fiber_count;
    struct rf_fiber fibers[FIBERS];
    struct rf_fiber *running;
};

static struct rf_server fiber_servers[SERVERS];
/* the server whose pass runs now */
static struct rf_server *current_server;
/* the current_server a pass found as it started, which it puts back as it
 * ends. one word serves every pass. a pass run inside a fiber's turn
 * overwrites it with the outer pass's server. the outer pass then leaves
 * current_server at its own server, not at the one it found */
static struct rf_server *previous_server;
/* the servers created since rfInitSystem. rfDestroyServer doesn't lower it,
 * and nothing reads it */
static int fiber_server_count;

void rfInitSystem(void)
{
    memset(fiber_servers, 0, sizeof(fiber_servers));
    current_server = NULL;
    previous_server = NULL;
    fiber_server_count = 0;
}

struct rf_server *rfCreateServer(Sint32 fibers)
{
    int i;
    int mask;
    struct rf_server *server;

#ifdef NONMATCHING
    if (fibers < 0 || fibers > FIBERS) {
        return NULL;
    }
#endif
    mask = get_imask();
    set_imask(IMASK_ALL);
    server = fiber_servers;
    for (i = 0; i < SERVERS; i++, server++) {
        if (!server->used) {
            break;
        }
    }
    if (i == SERVERS) {
        server = NULL;
    } else {
        server->fiber_max = fibers;
        server->fiber_count = 0;
        server->tick = 0;
        memset(server->fibers, 0, sizeof(server->fibers));
#ifndef NONMATCHING
        memset(server->initial, 0, sizeof(server->initial));
        setjmp(server->initial); /* NOLINT(bugprone-unused-return-value) */
#endif
        server->used = true;
        fiber_server_count++;
    }
    set_imask(mask);
    return server;
}

#ifdef NONMATCHING
/* set fiber's context to enter func with the stack pointer at the last word
 * of the fiber's stack. setjmp saves straight into the context. the original
 * instead copies a whole context from a 38-word jmp_buf, reading 26 words
 * past its end */
static void fiber_init_context(struct rf_fiber *fiber, void (*func)(void))
{
    int *stack = fiber->stack;

    setjmp(fiber->context);
    fiber->context[JMP_SP] = (int)&stack[fiber->stack_words - 1];
    fiber->context[JMP_PR] = (int)func;
}
#endif

Sint32 rfCreateFiber(struct rf_server *server, void (*func)(void), void *stack,
                     Uint32 size)
{
#ifndef NONMATCHING
    jmp_buf here;
#endif
    struct rf_fiber *fiber;
    int i;

#ifndef NONMATCHING
    memset(here, 0, sizeof(here));
#endif
#ifdef NONMATCHING
    for (i = 0, fiber = server->fibers; i < server->fiber_max; i++, fiber++) {
        if (fiber->state == FIBER_FREE) {
            break;
        }
    }
    if (i == server->fiber_max) {
        return -1;
    }
    server->fiber_count++;
#else
    /* @bug the original never adds to fiber_count, which fiber_free lowers.
     * the count then never reaches a fiber_max above 0, so the test never
     * refuses. the search takes the first free slot of all FIBERS. a pass
     * runs none at or past fiber_max. with every slot in use, the search runs
     * past the end of fibers */
    if (server->fiber_count == server->fiber_max) {
        return -1;
    }
    for (i = 0, fiber = server->fibers; fiber->state != FIBER_FREE;
         i++, fiber++) {
    }
#endif
    fiber->unk_08 = 0;
    size /= WORD_SIZE;
    fiber->state = FIBER_READY;
    fiber->wake_tick = server->tick;
    fiber->stack = stack;
    fiber->stack_words = size;
    fiber->on_free = NULL;
    fiber->level = 0;
    fiber->unk_11c = 0;
#ifdef NONMATCHING
    fiber_init_context(fiber, func);
#else
    memcpy(fiber->context, server->initial, sizeof(fiber->context));
    setjmp(here); /* NOLINT(bugprone-unused-return-value) */
    /* @bug here is a jmp_buf, 38 words, and the copy takes a context's 64.
     * the 26 words of stack past here land in the context's room */
    memcpy(fiber->context, here, sizeof(fiber->context));
    /* the fiber's first turn starts in func, with the stack pointer at the
     * last word of its stack */
    fiber->context[JMP_SP] = (int)&((int *)stack)[size - 1];
    fiber->context[JMP_PR] = (int)func;
#endif
    return i;
}

static void fiber_free(struct rf_server *server, struct rf_fiber *fiber)
{
    server->fiber_count--;
    fiber->state = FIBER_FREE;
    if (fiber->on_free) {
        fiber->on_free();
    }
}

void rfExitSystem(void)
{
    int i;
    struct rf_server *server;

    for (i = 0, server = fiber_servers; i < SERVERS; i++, server++) {
        if (server->used) {
            rfDestroyServer(server);
        }
    }
}

void rfDestroyServer(struct rf_server *server)
{
    int i;
    struct rf_fiber *fiber;

    for (i = 0, fiber = server->fibers; i < server->fiber_max; i++, fiber++) {
        if (fiber->state != FIBER_FREE) {
            fiber_free(server, fiber);
        }
    }
    memset(server, 0, sizeof(*server));
}

void rfEndFiber(void)
{
    current_server->running->state = FIBER_ENDED;
    rfSleepFiber(0);
}

Sint32 rfKillFiber(struct rf_server *server, Sint32 fiber)
{
    struct rf_fiber *killed;

    killed = &server->fibers[fiber];
    if (killed->state == FIBER_READY) {
        rfWakeupFiber(server, fiber);
        killed->state = FIBER_KILLED;
        return 0;
    }
    return -1;
}

void rfKillFiberLevel(struct rf_server *server, Sint32 level)
{
    int i;
    struct rf_fiber *fiber;

    for (i = 0, fiber = server->fibers; i < server->fiber_max; i++, fiber++) {
        if (fiber->state == FIBER_FREE) {
            continue;
        }
        if (fiber->level <= level) {
            rfKillFiber(server, i);
        }
    }
}

void rfWakeupFiber(struct rf_server *server, Sint32 fiber)
{
    struct rf_fiber *woken;

    woken = &server->fibers[fiber];
    if (woken->state != FIBER_FREE) {
        woken->wake_tick = server->tick;
    }
}

void rfSleepFiber(Sint32 ticks)
{
    current_server->running->wake_tick =
        ticks >= 0 ? current_server->tick + ticks : WAKE_NEVER;
    if (setjmp(current_server->running->context) == 0) {
        longjmp(current_server->scheduler, 1);
    }
}

void rfSleepVFiber(void)
{
    rfSleepFiber(1);
}

void rfExecFiberServer(struct rf_server *server)
{
    int fpscr;
    int i;
    struct rf_fiber *fiber;

    previous_server = current_server;
    current_server = server;
    fiber = server->fibers;
    i = 0;
    fpscr = get_fpscr();
    set_fpscr(PASS_FPSCR);
    /* NOLINTNEXTLINE(bugprone-unused-return-value) */
    setjmp(server->scheduler);
    /* rfSleepFiber's longjmp resumes here, and the pass starts again from
     * slot 0. C leaves i and fiber indeterminate after the longjmp, since the
     * loop changes them after setjmp. the port sets them again */
#ifdef NONMATCHING
    fiber = server->fibers;
    i = 0;
#endif
    for (; i < server->fiber_max; i++, fiber++) {
        server->running = fiber;
        switch (fiber->state) {
        case FIBER_FREE:
            break;
        case FIBER_ENDED:
            fiber_free(server, fiber);
            break;
        case FIBER_READY:
            if (fiber->wake_tick > server->tick) {
                break;
            }
#ifdef NONMATCHING
            /* longjmp loads the float registers and then FPSCR. a context
             * saved under the other FR bank would switch the registers out
             * as FPSCR loads. the port gives the context the scheduler's
             * FR bit first */
            fiber->context[JMP_FPSCR] =
                (fiber->context[JMP_FPSCR] & ~FPSCR_FR) |
                (server->scheduler[JMP_FPSCR] & FPSCR_FR);
#endif
            longjmp(fiber->context, 1);
            break;
        case FIBER_KILLED:
            /* the slot's next visit frees the fiber without resuming it. no
             * longjmp reaches the rfEndFiber stored here */
            fiber->state = FIBER_ENDED;
            fiber->context[JMP_PR] = (int)rfEndFiber;
            break;
        }
    }
    server->tick++;
    current_server = previous_server;
    set_fpscr(fpscr);
}
