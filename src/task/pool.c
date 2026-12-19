#include "task/pool.h"
#ifdef NONMATCHING
#include <stddef.h>
#endif
#if defined(DREAMCAST) && defined(NONMATCHING) && SHINE_SCENERY
#include "shine_stage.h"
#define GROW_COMMAND_POOL
#endif

enum { BLOCK_SIZE = 128 };

typedef struct Block {
    struct Block *next;
    unsigned char data[BLOCK_SIZE - sizeof(struct Block *)];
} Block;

Block *free_tail, *free_head, *pool;

#ifdef GROW_COMMAND_POOL
extern void syMallocStat(unsigned *total, unsigned *largest);

enum {
    EXTRA_PAGES = (POOL_CAPACITY - POOL_INITIAL) / POOL_GROWTH,
    HEAP_HEADER = 32
};
_Static_assert(POOL_INITIAL + EXTRA_PAGES * POOL_GROWTH == POOL_CAPACITY,
               "command pool growth must reach the full capacity");
static Block *pages[EXTRA_PAGES];
static unsigned page_count;

/* Called only with an empty queue. Existing commands keep their addresses. */
static void fill_pool(Block *blocks, unsigned count)
{
    for (unsigned i = 1; i < count; ++i) {
        blocks[i - 1].next = &blocks[i];
    }
    free_head = blocks;
    free_tail = &blocks[count - 1];
    free_tail->next = NULL;
    free_count = count;
}

static Block *allocate_page(void)
{
    unsigned bytes = POOL_GROWTH * sizeof(Block);
    unsigned total, largest;
    syMallocStat(&total, &largest);
    /* Splitting a free extent costs a new heap header. */
    if (largest < bytes || total < bytes + HEAP_HEADER + TASK_HEAP_RESERVE) {
        return NULL;
    }
    return syMalloc(bytes);
}

static int grow_pool(void)
{
    if (!pool || page_count == EXTRA_PAGES) {
        return 0;
    }
    Block *blocks = allocate_page();
    if (!blocks) {
        /* A pending disc read can delay retirement of the cache. Check
         * the budget again before taking any newly available memory. */
        shine_stage_unload();
        blocks = allocate_page();
        if (!blocks) {
            return 0;
        }
    }
    pages[page_count++] = blocks;
    fill_pool(blocks, POOL_GROWTH);
    return 1;
}
#endif

void init_pool(void)
{
#ifndef GROW_COMMAND_POOL
    unsigned i;
#endif
    Block *blocks = syMalloc(POOL_INITIAL * sizeof(Block));
#ifdef NONMATCHING
    if (!blocks) {
        pool = 0;
        free_head = 0;
        free_tail = 0;
        free_count = 0;
        return;
    }
#endif
    pool = blocks;
#ifdef GROW_COMMAND_POOL
    fill_pool(blocks, POOL_INITIAL);
#else
    for (i = 0; i < POOL_CAPACITY; i += 2) {
        Block *p = &blocks[i];
        blocks[i].next = &blocks[i + 1];
        p[1].next = &blocks[i + 2];
    }
    free_head = blocks;
    free_tail = &blocks[POOL_CAPACITY - 1];
    free_tail->next = 0;
    free_count = POOL_CAPACITY;
#endif
}

void finish_pool(void)
{
#ifdef NONMATCHING
    if (!pool) {
        return;
    }
#endif
#ifdef GROW_COMMAND_POOL
    while (page_count) {
        syFree(pages[--page_count]);
        pages[page_count] = NULL;
    }
#endif
    syFree(pool);
#ifdef NONMATCHING
    pool = 0;
    free_head = free_tail = 0;
    free_count = 0;
#endif
}

void *allocate_block(unsigned size)
{
    Block *block;
#ifdef NONMATCHING
    if (size > sizeof(free_head->data)) {
        return 0;
    }
#ifdef GROW_COMMAND_POOL
    if (!free_head && !grow_pool()) {
#else
    if (!free_head) {
#endif
        return 0;
    }
#else
    /* @bug the test bounds size by the whole block, not by its data. a size
     * of 125 to 127 passes and writes into the next block's link */
    if (size > sizeof(Block) - 1) {
        for (;;) {
        }
    }
#endif
    --free_count;
    block = free_head;
    if (block) {
        void *result = block->data;
        free_head = block->next;
        if (!free_head) {
            free_tail = 0;
        }
        return result;
    }
    for (;;) {
    }
}

void free_block(void *ptr)
{
    Block *block;
#ifdef NONMATCHING
    if (!ptr) {
        return;
    }
    ++free_count;
    block = (Block *)((char *)ptr - offsetof(Block, data));
#else
    ++free_count;
    block = (Block *)((char *)ptr - (int)sizeof(Block *));
#endif
    if (free_tail != 0) {
        free_tail->next = block;
        block->next = 0;
        free_tail = block;
    } else {
        free_head = block;
        block->next = 0;
        free_tail = free_head;
    }
}
