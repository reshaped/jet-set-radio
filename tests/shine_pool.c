#include <assert.h>
#include <stdlib.h>
#include "task/pool.h"
#include "shine_stage.h"

enum {
    PAGES = (POOL_CAPACITY - POOL_INITIAL) / POOL_GROWTH,
    PAGE_BYTES = POOL_GROWTH * 128,
    PAGE_BUDGET = PAGE_BYTES + 32 + TASK_HEAP_RESERVE
};
_Static_assert(POOL_CAPACITY == 10240, "retain the full command queue");

static void *allocations[PAGES + 1];
static unsigned live, requests, queries, unloads;
static unsigned total, largest, reclaim;
static int fail;

void *syMalloc(unsigned bytes)
{
    ++requests;
    assert(bytes == (live ? PAGE_BYTES : POOL_INITIAL * 128));
    if (fail) {
        return NULL;
    }
    assert(live <= PAGES);
    void *p = malloc(bytes);
    assert(p);
    allocations[live++] = p;
    return p;
}

void syFree(void *p)
{
    unsigned i = 0;
    while (i < live && allocations[i] != p) {
        ++i;
    }
    assert(i < live);
    allocations[i] = allocations[--live];
    free(p);
}

void syMallocStat(unsigned *available, unsigned *extent)
{
    ++queries;
    *available = total;
    *extent = largest;
}

void shine_stage_unload(void)
{
    ++unloads;
    total += reclaim;
    largest += reclaim;
    reclaim = 0;
}

static void test_capacity(void)
{
    unsigned *held[10240];
    total = PAGE_BUDGET;
    largest = PAGE_BYTES;
    init_pool();
    assert(live == 1 && free_count == POOL_INITIAL);
    for (unsigned i = 0; i < 10240; ++i) {
        held[i] = allocate_block(sizeof(*held[i]));
        assert(held[i]);
        *held[i] = i;
        assert(free_count ==
               (int)(POOL_INITIAL + (live - 1) * POOL_GROWTH - i - 1));
    }
    assert(live == PAGES + 1 && !free_count && queries == PAGES && !unloads);
    assert(!allocate_block(4) && queries == PAGES && !unloads);
    for (unsigned i = 0; i < 10240; ++i) {
        assert(*held[i] == i);
    }
    /* Recycle across allocations in return order, even at capacity. */
    free_block(held[9000]);
    free_block(held[3]);
    free_block(held[6500]);
    assert(free_count == 3);
    assert(allocate_block(4) == held[9000]);
    assert(allocate_block(4) == held[3]);
    assert(allocate_block(4) == held[6500]);
    assert(!free_count && queries == PAGES);
    finish_pool();
    assert(!live && !free_count && !allocate_block(4));
    finish_pool();
    assert(!live);
}

static void test_pressure(void)
{
    queries = unloads = 0;
    init_pool();
    for (unsigned i = 0; i < POOL_INITIAL; ++i) {
        assert(allocate_block(4));
    }
    assert(!free_count && live == 1);
    assert(!allocate_block(128) && !queries && !unloads);
    unsigned before = requests;
    /* No spare header after the split. An in-flight read retains the
     * arena on this attempt. Retry on a later command. */
    total = PAGE_BUDGET - 32;
    largest = PAGE_BYTES;
    assert(!allocate_block(4) && unloads == 1 && requests == before);
    assert(!free_count && live == 1);
    total = PAGE_BUDGET;
    largest = PAGE_BYTES - 32;
    assert(!allocate_block(4) && unloads == 2 && requests == before);
    largest = PAGE_BYTES;
    fail = 1;
    assert(!allocate_block(4) && !free_count && live == 1);
    fail = 0;
    largest = PAGE_BYTES - 32;
    total = PAGE_BUDGET - 32;
    reclaim = 32;
    assert(allocate_block(4) && !reclaim && free_count == POOL_GROWTH - 1 &&
           live == 2);
    finish_pool();
    assert(!free_count && !live);
}

int main(void)
{
    fail = 1;
    init_pool();
    assert(!free_count && !allocate_block(4) && requests == 1);
    finish_pool();
    fail = 0;
    test_capacity();
    test_pressure();
    return 0;
}
