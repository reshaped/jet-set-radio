#include <sg_mmu.h>

#define MMUCR_TI 4
#define URB_SHIFT 18
#define URB_MASK 63
/* the UTLB's address and data arrays, an entry every 1 << UTLB_ENTRY_SHIFT
 * bytes */
#define UTLB_COUNT 64
#define UTLB_ENTRY_SHIFT 8
#define UTLB_ADDR(i) (*(Uint32 *)(0xf6000000 + ((i) << UTLB_ENTRY_SHIFT)))
#define UTLB_DATA(i) (*(Uint32 *)(0xf7000000 + ((i) << UTLB_ENTRY_SHIFT)))
#define VPN_MASK 0xfffffc00
/* the physical address bits a page of each size maps, from bit 28 down */
#define PAGE_1K_BITS 0x1ffffc00
#define PAGE_4K_BITS 0x1ffff000
#define PAGE_64K_BITS 0x1fff0000
#define PAGE_1M_BITS 0x1ff00000
/* a UTLB entry's data bits, as PTEL lays them out. VALID is the address
 * array's V bit too. PTEL_PR_RW is PR 01, read and write in privileged mode
 * only */
#define VALID 0x100
#define PTEL_SZ1 0x80
#define PTEL_PR_RW 0x20
#define PTEL_SZ0 0x10
#define PTEL_C 0x8
#define PTEL_D 0x4
#define PTEL_SH 0x2
#define PTEL_WT 0x1
/* @bug PAGE_FLAGS holds PTEL_SZ0, so a 1K page maps as 4K and a 64K page as
 * 1M */
#define PAGE_FLAGS (VALID | PTEL_PR_RW | PTEL_SZ0 | PTEL_C | PTEL_D | PTEL_SH)
#define CACHE_BITS (PTEL_C | PTEL_WT)

const char *const sygMmuBuild = "\nsyMmu Ver 1.50 Build:May 31 1999 16:25:13\n";
const Uint8 sygMmuVer[4] = {1, 5, 0, 0};

/* @bug urb goes unread: MMUCR always takes URB 1 */
void syMmuInit(Uint8 urb)
{
    MMUCR = (1 << URB_SHIFT) | MMUCR_TI | MMUCR_AT;
}

SYMMU syMmuAddEntry(void *physical, void *logical, SY_MMU_PAGESIZE size)
{
    Uint32 index;
    Uint32 address;
    Uint32 mask;
    Uint32 bits;
    Uint32 data;
    SYMMU result;

    for (index = (MMUCR >> URB_SHIFT) & URB_MASK; index < UTLB_COUNT; index++) {
        if ((UTLB_ADDR(index) & VALID) != VALID) {
            break;
        }
    }
    if (index == UTLB_COUNT) {
        result = SYD_MMU_INVALID;
        goto done;
    }

    address = ((Uint32)logical & VPN_MASK) | VALID;
    /* @bug a size other than the four SYD_MMU_PAGESIZE_ values leaves bits
     * and mask uninitialized */
    switch (size) {
    case SYD_MMU_PAGESIZE_1K:
        bits = 0;
        mask = PAGE_1K_BITS;
        break;
    case SYD_MMU_PAGESIZE_4K:
        bits = PTEL_SZ0;
        mask = PAGE_4K_BITS;
        break;
    case SYD_MMU_PAGESIZE_64K:
        bits = PTEL_SZ1;
        mask = PAGE_64K_BITS;
        break;
    case SYD_MMU_PAGESIZE_1M:
        bits = PTEL_SZ1 | PTEL_SZ0;
        mask = PAGE_1M_BITS;
        break;
#ifdef NONMATCHING
    default:
        return SYD_MMU_INVALID;
#endif
    }
    data = ((Uint32)physical & mask) | bits | PAGE_FLAGS;
    UTLB_ADDR(index) = address;
    UTLB_DATA(index) = data;
    result = index;
done:
    return result;
}

void syMmuDeleteEntry(SYMMU index)
{
    if (index >= UTLB_COUNT) {
        return;
    } else {
        Uint32 address = UTLB_ADDR(index);
        address &= ~VALID;
        UTLB_ADDR(index) = address;
        UTLB_DATA(index) = 0;
    }
}

void syMmuCacheCtrl(SYMMU index, SY_MMU_CACHE mode)
{
    if (index < UTLB_COUNT) {
        Uint32 data = UTLB_DATA(index);
        UTLB_DATA(index) = (data & ~CACHE_BITS) | mode;
    }
}
