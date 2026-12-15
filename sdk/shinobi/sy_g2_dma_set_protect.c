#include <machine.h>
#include <sg_syg2.h>
#include <sg_xpt.h>
#include <sy_g2_work.h>

/* the G2 bus's DMA protection register, through P2. syG2DmaSetProtect
 * writes it PROTECT_KEY, first's megabyte from bit PROTECT_FIRST_SHIFT and
 * last's from bit 0. an address's megabyte is its PROTECT_MB_BITS, shifted
 * down PROTECT_MB_SHIFT bits */
#define PROTECT (*(volatile Uint32 *)0xa05f78bc)
#define PROTECT_KEY 0x46590000
#define PROTECT_FIRST_SHIFT 8
#define PROTECT_MB_BITS 0x07f00000
#define PROTECT_MB_SHIFT 20

/* the word syG2DmaSetProtect last wrote to PROTECT, or 0 before its first call.
 * the library exports syG2DmaProtect, which no header declares */
/* NOLINTBEGIN(misc-use-internal-linkage) */
Uint32 syG2DmaProtect = 0;
/* NOLINTEND(misc-use-internal-linkage) */

SYE_G2_ERR syG2DmaSetProtect(Uint32 first, Uint32 last)
{
    Sint32 mask;
    Uint32 first_mb;
    Uint32 last_mb;
    Uint32 protect;

    mask = get_imask();
    set_imask(IMASK_ALL);
    first_mb = (first & PROTECT_MB_BITS) >> PROTECT_MB_SHIFT;
    last_mb = (last & PROTECT_MB_BITS) >> PROTECT_MB_SHIFT;
    protect = (first_mb << PROTECT_FIRST_SHIFT) | last_mb;
    goto set;
set:
    syG2DmaProtect = PROTECT = protect | PROTECT_KEY;
    set_imask(mask);
    return SYE_G2_ERR_NOTHING;
}
