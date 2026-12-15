/* the Shinobi heap. syMalloc and malloc, syFree and free, syRealloc and
 * realloc, and syCalloc and calloc each call through sygMallocIFPtr.
 * syMallocChangeIF replaces that interface */
#include <machine.h>
#include <sg_xpt.h>
#include <shinobi.h>
#include <stdlib.h>
#ifdef NONMATCHING
#include <string.h>
#endif

/* the heap's 32-byte unit. a block is a run of units, and its first unit is
 * its header */
union heap_unit {
    struct {
        union heap_unit *next; /* the next free block, while this is free */
        unsigned units; /* the block's size in units, the header included */
    } header;
    struct {
        char bytes[32];
    } unit;
};

#define WORD_SIZE 4

#ifdef NONMATCHING
/* the units a block needs for size bytes, its header included. dividing
 * first can't wrap, as the original's size + 31 does past 0xffffffe0 */
static Uint32 heap_units(Uint32 size)
{
    return size / sizeof(union heap_unit) +
           (size % sizeof(union heap_unit) != 0) + 1;
}
#endif

/* the library exports these names, which no header declares */
/* NOLINTBEGIN(misc-use-internal-linkage) */
void *syMalloc_default_malloc(Uint32 size);
void syMalloc_default_free(void *ptr);
void *syMalloc_default_calloc(Uint32 nmemb, Uint32 size);
void *syMalloc_default_realloc(void *ptr, Uint32 size);

/* the build stamp and version, which no code reads */
char *const sygMallocBuild = "\nsyMalloc Ver 1.50 Build:May 31 1999 16:39:06\n";
const Uint8 sygMallocVer[4] = {1, 5, 0, 0};
/* the heap's own functions, which syMallocChangeIF selects for a null
 * malloc_if */
const SYS_MALLOC_IF sygMallocIF = {
    syMalloc_default_malloc, syMalloc_default_free, syMalloc_default_calloc,
    syMalloc_default_realloc};

SYS_MALLOC_IF *sygMallocIFPtr;
/* the free list is circular and in address order. it runs through
 * sygMallocBase, a header of 0 units that no request fits. a search starts
 * after sygMallocFreep, where the last search or free stopped */
union heap_unit sygMallocBase;
union heap_unit *sygMallocFreep;
/* NOLINTEND(misc-use-internal-linkage) */
/* the heap's start and its size in bytes. heap_first holds the start again,
 * and only the port's heap_can_grow reads it or heap_size */
static char *heap_base;
static Uint32 heap_size;
static char *heap_first;

void syMallocInit(void *heap, Uint32 size)
{
    union heap_unit *block;

#ifdef NONMATCHING
    /* skip to the first 32-byte boundary, and take the bytes skipped from
     * size. a null heap, or one smaller than the skip, gets size 0 */
    size_t prefix = -(size_t)heap & (sizeof(*block) - 1);

    if (heap == NULL || size < prefix) {
        size = 0;
    } else {
        heap = (char *)heap + prefix;
        size -= prefix;
    }
    heap_first = heap_base = heap;
#else
    /* @bug the start rounds up, but size keeps the bytes skipped, so the heap
     * can end up to 31 bytes past heap + size. a size under 32 still frees a
     * block of no units */
    heap_first = heap_base = (char *)(((Uint32)heap + 31) & ~31UL);
#endif
    size &= ~31UL;
    heap_size = size;
    sygMallocBase.header.next = sygMallocFreep = &sygMallocBase;
    sygMallocBase.header.units = 0;
    syMallocChangeIF(NULL);
#ifdef NONMATCHING
    if (size == 0) {
        return;
    }
#endif
    /* free the heap onto the list as one block */
    block = (union heap_unit *)heap_base;
    block->header.units = size / sizeof(union heap_unit);
    free(block + 1);
}

SYS_MALLOC_IF *syMallocChangeIF(SYS_MALLOC_IF *malloc_if)
{
    SYS_MALLOC_IF *before = sygMallocIFPtr;

    if (malloc_if == NULL) {
        sygMallocIFPtr = (SYS_MALLOC_IF *)&sygMallocIF;
    } else {
        sygMallocIFPtr = malloc_if;
    }
    return before;
}

void syMallocFinish(void)
{
}

void syMallocStat(Uint32 *wholeFreeSize, Uint32 *biggestFreeBlockSize)
{
    Uint32 biggest;
    Uint32 whole;
    union heap_unit *block;
    union heap_unit *before;
    Uint16 mask;

    mask = get_imask();
    set_imask(IMASK_ALL);
    before = sygMallocFreep;
    whole = 0;
    biggest = 0;
    for (block = before->header.next;;
         before = block, block = block->header.next) {
        if (block->header.units > 0) {
            whole += block->header.units - 1;
            if (biggest < block->header.units - 1) {
                biggest = block->header.units - 1;
            }
        }
        if (block == sygMallocFreep) {
            break;
        }
    }
    *wholeFreeSize = whole * sizeof(union heap_unit);
    *biggestFreeBlockSize = biggest * sizeof(union heap_unit);
    set_imask(mask);
}

void *syMalloc(Uint32 size)
{
    return sygMallocIFPtr->malloc(size);
}

void *malloc(size_t size)
{
    return sygMallocIFPtr->malloc(size);
}

/* take the first free block after sygMallocFreep with room for size bytes
 * and a header, or return null. a larger block gives up its end, and keeps
 * its place in the list */
void *syMalloc_default_malloc(Uint32 size)
{
    union heap_unit *block;
    union heap_unit *before;
    unsigned units;
    Uint16 mask;

    mask = get_imask();
    set_imask(IMASK_ALL);
#ifdef NONMATCHING
    units = heap_units(size);
#else
    /* @bug size + 31 wraps for a size past 0xffffffe0, and the request asks
     * for one unit, a header alone */
    units =
        ((size + sizeof(union heap_unit) - 1) / sizeof(union heap_unit)) + 1;
#endif
    before = sygMallocFreep;
    for (block = before->header.next;;
         before = block, block = block->header.next) {
        if (block->header.units >= units) {
            if (block->header.units == units) {
                before->header.next = block->header.next;
            } else {
                block->header.units -= units;
                block += block->header.units;
                block->header.units = units;
            }
            sygMallocFreep = before;
            set_imask(mask);
            return block + 1;
        }
        if (block == sygMallocFreep) {
            set_imask(mask);
            return NULL;
        }
    }
    set_imask(mask);
}

void syFree(void *ptr)
{
    sygMallocIFPtr->free(ptr);
}

void free(void *ptr)
{
    sygMallocIFPtr->free(ptr);
}

/* return ptr's block to the free list, merged with any free block on either
 * side. a null ptr does nothing */
void syMalloc_default_free(void *ptr)
{
    union heap_unit *block;
    union heap_unit *before;
    Uint16 mask;

    mask = get_imask();
    set_imask(IMASK_ALL);
    if (ptr != NULL) {
        block = (union heap_unit *)ptr - 1;
        /* find the free block below it, or the highest free block when the
         * block lies where the list wraps */
        for (before = sygMallocFreep;
             !(block > before && block < before->header.next);
             before = before->header.next) {
            if (before >= before->header.next &&
                (block > before || block < before->header.next)) {
                break;
            }
        }
        if (block + block->header.units == before->header.next) {
            block->header.units += before->header.next->header.units;
            block->header.next = before->header.next->header.next;
        } else {
            block->header.next = before->header.next;
        }
        if (before + before->header.units == block) {
            before->header.units += block->header.units;
            before->header.next = block->header.next;
        } else {
            before->header.next = block;
        }
        sygMallocFreep = before;
    }
    set_imask(mask);
}

void *syRealloc(void *ptr, Uint32 size)
{
    return sygMallocIFPtr->realloc(ptr, size);
}

void *realloc(void *ptr, size_t size)
{
    return sygMallocIFPtr->realloc(ptr, size);
}

#ifdef NONMATCHING
/* whether units fit once old is freed: in one free block, or in old and its
 * free neighbors. the walk returns 0 at a free block outside the heap */
static int heap_can_grow(union heap_unit *old, Uint32 units)
{
    union heap_unit *block = sygMallocFreep;
    Uint32 room = old->header.units;

    do {
        block = block->header.next;
        if (block != &sygMallocBase &&
            ((char *)block < heap_first ||
             (char *)block >= heap_first + heap_size)) {
            return 0;
        }
        if (block->header.units >= units) {
            return 1;
        }
        if (block + block->header.units == old ||
            old + old->header.units == block) {
            room += block->header.units;
            if (room >= units) {
                return 1;
            }
        }
    } while (block != sygMallocFreep);
    return 0;
}
#endif

/* @bug the original frees ptr's block before it looks for the new one, so a
 * request no free block can meet returns null with ptr freed */
void *syMalloc_default_realloc(void *ptr, Uint32 size)
{
    union heap_unit *to;
    union heap_unit *from;
    union heap_unit *before;
    union heap_unit *block;
#ifndef NONMATCHING
    union heap_unit *rest;
#endif
    Uint32 units;
    Uint32 kept;
    Uint16 mask;

    mask = get_imask();
    set_imask(IMASK_ALL);
#ifdef NONMATCHING
    if (!ptr) {
        set_imask(mask);
        return malloc(size);
    }
    units = heap_units(size);
    to = (union heap_unit *)ptr - 1;
    if (units > to->header.units && !heap_can_grow(to, units)) {
        set_imask(mask);
        return NULL;
    }
#else
    /* @bug a null ptr isn't taken as a malloc: its header is read at
     * 0xffffffe0 */
    units =
        ((size + sizeof(union heap_unit) - 1) / sizeof(union heap_unit)) + 1;
    to = (union heap_unit *)ptr - 1;
#endif
    if (units <= to->header.units) {
        kept = units;
    } else {
        kept = to->header.units;
    }
#ifndef NONMATCHING
    if (0) {
        rest = to + units;
        rest->header.units = kept - units;
        to->header.units = units;
        free(rest + 1);
        return ptr;
    }
    if (0) {
    }
#endif
    from = (union heap_unit *)ptr;
    free(ptr);
    before = sygMallocFreep;
    for (block = before->header.next;;
         before = block, block = block->header.next) {
        if (block->header.units >= units) {
            if (block->header.units == units) {
                before->header.next = block->header.next;
            } else {
                block->header.units -= units;
                block += block->header.units;
            }
#ifdef NONMATCHING
            /* the two payloads can overlap. kept includes one header */
            memmove(block + 1, from, (kept - 1) * sizeof(*from));
#else
            if (from == block + 1) {
            } else if (from < block + 1) {
                /* @bug the copy starts at the old payload's first unit,
                 * from[0], not its last. it moves from[1 - kept] to from[0]
                 * into block[2] to block[kept + 1]. block[1] is never
                 * written, and block[kept + 1] can lie past the new block */
                for (to = block + 1 + kept; to > block + 1;) {
                    *to-- = *from--;
                }
            } else if (from > block + 1) {
                /* @bug the copy moves kept units, one more than the
                 * smaller payload holds. when the new payload is no larger
                 * than the old, the extra unit lands past the new block */
                for (to = block + 1; to < block + 1 + kept;) {
                    *to++ = *from++;
                }
            }
#endif
            block->header.units = units;
            sygMallocFreep = before;
            set_imask(mask);
            return block + 1;
        }
        if (block == sygMallocFreep) {
            set_imask(mask);
            return NULL;
        }
    }
}

void *syCalloc(Uint32 count, Uint32 size)
{
    return sygMallocIFPtr->calloc(count, size);
}

void *calloc(size_t nmemb, size_t size)
{
    return sygMallocIFPtr->calloc(nmemb, size);
}

/* allocate nmemb records of size bytes through malloc, and clear them */
void *syMalloc_default_calloc(Uint32 nmemb, Uint32 size)
{
    Uint8 *block;
#ifndef NONMATCHING
    Uint32 at;
#endif
    Uint16 mask;

    mask = get_imask();
    set_imask(IMASK_ALL);
#ifdef NONMATCHING
    if (nmemb && size > (Uint32)-1 / nmemb) {
        set_imask(mask);
        return NULL;
    }
#endif
    /* @bug the original doesn't check that nmemb * size fits 32 bits. a
     * product that wraps gets a block too small for nmemb records */
    size *= nmemb;
    if ((block = malloc(size)) != NULL) {
#ifdef NONMATCHING
        memset(block, 0, size);
#else
        /* the word stores clear size rounded up to a multiple of WORD_SIZE,
         * which the block's 32-byte units hold. the byte loop runs only while
         * its offset is below size & (WORD_SIZE - 1). every byte it clears is
         * 0 already */
        for (at = 0; at < size; at += WORD_SIZE) {
            *(Uint32 *)(block + at) = 0;
        }
        for (at -= WORD_SIZE; at < (size & (WORD_SIZE - 1)); at++) {
            block[at] = 0;
        }
#endif
        set_imask(mask);
        return block;
    } else {
        set_imask(mask);
        return NULL;
    }
}
