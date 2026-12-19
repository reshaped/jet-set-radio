#ifndef JGR_TASK_POOL_H
#define JGR_TASK_POOL_H

void *syMalloc(unsigned size);
void syFree(void *ptr);
/* Leave space for new tasks when allocating command history or scenery. */
enum { TASK_HEAP_RESERVE = 128 * 1024 };
void clear_bytes(void *address, unsigned size);
/* Shine allocates more command history only when the queue needs it.
 * finish_pool returns every allocation, including blocks still in use. */
enum { POOL_CAPACITY = 10240 };
#if defined(DREAMCAST) && defined(NONMATCHING) && SHINE_SCENERY
/* Reserve three seconds of typical command traffic. Grow in 32 KiB
 * increments so a short burst need not evict the resident district. */
enum { POOL_INITIAL = 3584, POOL_GROWTH = 256 };
#else
enum { POOL_INITIAL = POOL_CAPACITY };
#endif
void init_pool(void);
void finish_pool(void);
/* Free blocks in the memory already allocated. */
extern int free_count;
/* take a free block and return its data, which holds 124 bytes on the SH-4.
 * size must not exceed that. with no block free, or for a size over 127, the
 * original never returns. the port returns null instead. it also returns
 * null for a size over the data's 124 bytes */
void *allocate_block(unsigned size);
/* return the block whose data allocate_block returned. the port ignores
 * null. free blocks are reused in the order they were returned */
void free_block(void *ptr);

#endif
