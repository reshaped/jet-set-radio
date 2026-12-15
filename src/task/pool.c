#include "task/pool.h"
#ifdef NONMATCHING
#include <stddef.h>
#endif

enum { BLOCK_SIZE = 128 };

typedef struct Block {
    struct Block *next;
    unsigned char data[BLOCK_SIZE - sizeof(struct Block *)];
} Block;

Block *free_tail, *free_head, *pool;

void init_pool(void)
{
    unsigned i;
    Block *blocks = syMalloc(POOL_CAPACITY * sizeof(Block));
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
    for (i = 0; i < POOL_CAPACITY; i += 2) {
        Block *p = &blocks[i];
        blocks[i].next = &blocks[i + 1];
        p[1].next = &blocks[i + 2];
    }
    free_head = blocks;
    free_tail = &blocks[POOL_CAPACITY - 1];
    free_tail->next = 0;
    free_count = POOL_CAPACITY;
}

void finish_pool(void)
{
#ifdef NONMATCHING
    if (!pool) {
        return;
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
    if (!free_head || size > sizeof(free_head->data)) {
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
