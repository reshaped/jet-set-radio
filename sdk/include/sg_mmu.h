/* the SH-4's address translation: the entries of its TLB */
#ifndef SG_MMU_H
#define SG_MMU_H
#include <sg_xpt.h>

/* an entry's index in the TLB, or SYD_MMU_INVALID for none */
typedef Uint32 SYMMU;
typedef Sint8 SY_MMU_PAGESIZE;
typedef Sint8 SY_MMU_CACHE;

/* syMmuAddEntry's page sizes */
#define SYD_MMU_PAGESIZE_1K 1
#define SYD_MMU_PAGESIZE_4K 2
#define SYD_MMU_PAGESIZE_64K 3
#define SYD_MMU_PAGESIZE_1M 4
#define SYD_MMU_INVALID 0xff
/* syMmuCacheCtrl's modes, as an entry's C and WT bits hold them. none is
 * the mode its name says. MMU_CACHEE_WT sets C alone, which caches the page
 * copy-back. MMU_CACHEE_WB sets C and WT, which caches it write-through.
 * MMU_CACHED sets neither, which leaves it uncached */
#define MMU_CACHEE_WT 0x08
#define MMU_CACHEE_WB 0x09
#define MMU_CACHED 0
/* MMUCR is the MMU's control register, and MMUCR_AT is its bit that turns
 * address translation on */
#define MMUCR (*(Uint32 *)0xff000010)
#define MMUCR_AT 1

/* turn address translation on, invalidate every entry of the TLB, and set
 * MMUCR's URB field to 1 */
/* @bug urb goes unread */
void syMmuInit(Uint8 urb);
/* map the page at logical to the page at physical, and return the entry's
 * index. the entry is the first one free from MMUCR's URB field up. when
 * none is free, it returns SYD_MMU_INVALID.
 *
 * size is a SYD_MMU_PAGESIZE_ value. for any other, the port returns
 * SYD_MMU_INVALID */
/* @bug for a size that is no SYD_MMU_PAGESIZE_ value, the original writes an
 * entry from unset values */
/* @bug in the port as in the original, a 1K page's entry takes a 4K page's
 * size bits. a 64K page's takes a 1M page's */
SYMMU syMmuAddEntry(void *physical, void *logical, SY_MMU_PAGESIZE size);
/* free entry index. an index past the TLB's last entry changes nothing */
void syMmuDeleteEntry(SYMMU index);
/* clear entry index's two cache bits, then OR mode in. an index past the
 * TLB's last entry changes nothing */
void syMmuCacheCtrl(SYMMU index, SY_MMU_CACHE mode);

#endif
