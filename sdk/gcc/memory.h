/* SH4ZAM's copy and fill, and the test of where the port's memcpy and
 * memset may use them */
#ifndef JGR_GCC_MEMORY_H
#define JGR_GCC_MEMORY_H

#include <sh4zam/shz_mem.h>
#include <stdint.h>

/* system RAM's 16 MiB start at SYSTEM_RAM in P0, and at SYSTEM_RAM with bit
 * 31 set in P1. SYSTEM_RAM_MASK clears bit 31 and the offset within a 16 MiB
 * block */
#define SYSTEM_RAM 0x0c000000U
#define SYSTEM_RAM_MASK 0x7f000000U

/* whether size is nonzero and the size bytes at address start and end in
 * system RAM without wrapping. memcpy and memset hand SH4ZAM only such a
 * range, and any other gets the SDK's loops. SH4ZAM's copy and fill allocate
 * cache lines with MOVCA.L, which is undefined outside cached RAM. they also
 * choose their own store widths and order. those matter in uncached P2, the
 * store queues and hardware registers */
static inline int zam_in_system_ram(uintptr_t address, size_t size)
{
    uintptr_t last = address + size - 1;
    return last >= address && (address & SYSTEM_RAM_MASK) == SYSTEM_RAM &&
           (last & SYSTEM_RAM_MASK) == SYSTEM_RAM;
}

#endif
