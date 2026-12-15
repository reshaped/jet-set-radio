/* the texture cache's allocator. its blocks cover the buffer
 * njInitCacheTextureBuffer gives it, end to end. they link in address order
 * into a ring, which a sentinel outside the buffer closes. a block's neighbors
 * in the ring are its neighbors in memory, unless one is the sentinel */
#include <ninja.h>
#include <sg_xpt.h>

#define BLOCK_MARK 0xa5

/* the bytes ahead of the address a block hands out */
#define BLOCK_HEADER 32

/* a request takes need bytes: its size plus BLOCK_HEADER, rounded up to a
 * multiple of ROUND_MASK + 1 */
#define ROUND_MASK 31

/* the most bytes a taken block holds past need. a larger remainder splits off
 * as a free block */
#define SLACK_MAX 64

struct block {
    Sint16 mark;
    Sint16 taken;
    Int size; /* including the header */
    struct block *next;
    struct block *prev;
    Uint8 unk_10[20];
};

/* the ring's sentinel, outside the buffer and always taken, so that no block
 * merges with it */
static struct block ring;
/* the buffer's first block, which nothing reads */
static struct block *first;

void njInitCacheTextureBuffer(Sint8 *addr, Uint32 size)
{
    struct block *block = (struct block *)addr;

    ring.size = sizeof(ring);
    ring.mark = BLOCK_MARK;
    ring.taken = TRUE;
    ring.next = ring.prev = block;
    block->size = size;
    block->mark = BLOCK_MARK;
    block->taken = FALSE;
    block->next = block->prev = &ring;
    first = ring.next;
}

/* take the first free block, in address order, of at least need bytes. it
 * returns the address past the block's header, or null when no free block is
 * that large. each block starts a multiple of ROUND_MASK + 1 bytes into the
 * buffer. BLOCK_HEADER is such a multiple too, so the address returned is
 * 32-byte aligned when the buffer is */
void *njCacheTextureMalloc(Uint32 size)
{
    struct block *block;
    struct block *rest;
    Int need = (size + BLOCK_HEADER + ROUND_MASK) & ~ROUND_MASK;

    for (block = ring.next; block != &ring; block = block->next) {
        if (!block->taken && block->size >= need) {
            if (block->size - need > SLACK_MAX) {
                rest = (struct block *)((Uint8 *)block + need);
                rest->size = block->size - need;
                rest->mark = BLOCK_MARK;
                rest->taken = FALSE;
                block->next->prev = rest;
                rest->next = block->next;
                block->next = rest;
                rest->prev = block;
                block->size = need;
            }
            block->taken = TRUE;
            return (Uint8 *)block + BLOCK_HEADER;
        }
    }
    return NULL;
}

/* free the block whose header lies before addr, and merge it with each free
 * neighbor. an addr whose header lacks BLOCK_MARK is left alone */
void njCacheTextureFree(void *addr)
{
    struct block *block = (struct block *)((Uint8 *)addr - BLOCK_HEADER);

    if (block->mark == BLOCK_MARK) {
        if (!block->prev->taken) {
        join: /* NOLINT(clang-diagnostic-unused-label) */
            block->next->prev = block->prev;
            block->prev->next = block->next;
            block->prev->size += block->size;
            block = block->prev;
        }
        if (!block->next->taken) {
            block->next->next->prev = block;
            block->size += block->next->size;
            block->next = block->next->next;
        }
        block->taken = FALSE;
    }
}
