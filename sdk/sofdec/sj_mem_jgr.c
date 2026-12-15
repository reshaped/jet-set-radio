/* the memory joints as the game links them. SJMEM_Init and SJMEM_Finish nest,
 * and the outermost call of either frees every joint. SJMEM_PutChunk and
 * SJMEM_UngetChunk ignore a chunk whose len isn't positive or whose data is
 * null */
#define SJMEM_JGR
#include <sofdec/sj_mem.c>
