/* Reproduce the title demo's fading track allocation while the geometry
 * cache has a read in flight. Exercise both outcomes of cancellation. */
#include <assert.h>
#include <setjmp.h>
#include <stdlib.h>
#include "task/task.h"
#include "task/pool.h"
#include "draw/matrix.h"
#include "crash.h"
#include "shine_stage.h"

RootTask root_task;
static unsigned unloads, allocations, registrations;
static int can_cancel, out_of_memory = 1;
static jmp_buf heap_error;

void *syMalloc(unsigned bytes)
{
    ++allocations;
    return out_of_memory ? NULL : malloc(bytes);
}

void syMallocStat(unsigned *total, unsigned *largest)
{
    assert(out_of_memory);
    *total = 1568;
    *largest = 480;
}

void shine_stage_unload(void)
{
    ++unloads;
    if (can_cancel) {
        out_of_memory = 0;
    }
}

_Noreturn void crash_task_heap(unsigned id, unsigned bytes, unsigned total,
                               unsigned largest)
{
    assert(id == 0x139 && bytes == 764 && total == 1568 && largest == 480);
    longjmp(heap_error, 1);
}

void register_task(Task *task)
{
    assert(task);
    ++registrations;
}

void append_task(Task *last, Task *parent, Task *task)
{
    abort();
}

void(njUnitMatrix)(NinjaMatrix *matrix)
{
    assert(matrix);
}

int main(void)
{
    if (!setjmp(heap_error)) {
        create_task_with_arg(0, 0, 0, 0, 0, 764, 0x139, 0, 0);
        assert(0);
    }
    assert(unloads == 1 && allocations == 2 && !registrations);
    assert(!root_task.task.child);
    can_cancel = 1;
    Task *track = create_task_with_arg(0, 0, 0, 0, 0, 764, 0x139, 0, 0);
    assert(unloads == 2 && registrations == 1 && track == root_task.task.child);
    out_of_memory = 1;
    Task *child = create_task(track, 0, 0, 0, 0, sizeof(Task), 3, 0);
    assert(unloads == 3 && registrations == 2 && child == track->child);
    free(child);
    free(track);
    return 0;
}
