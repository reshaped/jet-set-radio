/* two of the video memory allocator's calls, for two buffers interleaved in
 * one block. kmvtxbuf_kamui_lib.c makes them for the tile accelerator's two
 * buffers */
#ifndef FBALLOC_H
#define FBALLOC_H
#include <kamui.h>

/* allocate the tile accelerator's two buffers in bank 0 of video memory,
 * interleaved a long at a time. each takes size bytes, rounded up to a multiple
 * of 32. *first and *second get their offsets in the 32-bit view. it returns
 * KMSTATUS_NOT_ENOUGH_MEMORY when no free block holds both or no block record
 * is left. neither output is then written. otherwise it returns
 * KMSTATUS_SUCCESS */
KMSTATUS kmiTAallocEx(KMINT32 size, PKMDWORD *first, PKMDWORD *second);
/* free the block that holds two interleaved buffers. first and second are their
 * offsets in the 32-bit view, as kmiTAallocEx, kmiFBallocEx and kmiFBalloc
 * store them. kmiFBfree gets first's offset in the 64-bit view, and second's
 * only when that call fails. kmiFBfreeEx returns the last kmiFBfree's status */
KMSTATUS kmiFBfreeEx(PKMDWORD first, PKMDWORD second);

#endif
