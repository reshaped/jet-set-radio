#ifndef JGR_TASK_POOL_H
#define JGR_TASK_POOL_H

void *syMalloc(unsigned size);
void syFree(void *ptr);
void clear_bytes(void *address, unsigned size);
/* init_pool takes POOL_CAPACITY blocks from the heap, all of them free.
 * finish_pool gives them back to the heap, those still in use included */
void init_pool(void);
void finish_pool(void);
enum { POOL_CAPACITY = 10240 };
/* the count of free blocks */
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
