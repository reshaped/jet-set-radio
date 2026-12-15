/* Shinobi store queues. while address translation is on, sySqInit maps the
 * queue area through 25 one-megabyte pages. they cover main memory and the
 * tile accelerator's polygon and YUV FIFOs */
#include <sg_mmu.h>
#include <sg_sq.h>

#define PAGE_SIZE 0x100000
/* an address's bits 28 to 24 number its 16 MB area of physical memory,
 * whatever its region. they are AREA_MASK from AREA_SHIFT. AREA_OFFSET keeps
 * the bits below them, its place in the area */
#define AREA_SHIFT 24
#define AREA_MASK 31
#define AREA_OFFSET(address)                                                   \
    (((address) << (32 - AREA_SHIFT)) >> (32 - AREA_SHIFT))
/* main memory's first physical address, the address past its last, and its
 * first cached address */
#define MAIN_MEM_FIRST 0x0c000000
#define MAIN_MEM_END 0x0d000000
#define MAIN_MEM_CACHED 0x8c000000
/* the tile accelerator's FIFOs: polygons from TA_FIFO, and YUV data from
 * YUV_FIFO. the queue area maps them from SQ_TA and SQ_YUV */
#define TA_FIFO 0x10000000
#define YUV_FIFO 0x10800000
#define SQ_RAM 0xe0000000
#define SQ_TA 0xe1000000
#define SQ_YUV 0xe1800000
#define RAM_PAGES 16
#define POLY_PAGES 8
#define YUV_PAGES 1

const char *const sygSqBuild = "\nsySq Ver 1.50 Build:May 31 1999 16:26:00\n";
const Uint8 sygSqVer[4] = {1, 5, 0, 0};

SYMMU sygSqMmuWorkRAMEntry[RAM_PAGES];
SYMMU sygSqMmuTAFIFO_POLYEntry[POLY_PAGES];
SYMMU sygSqMmuTAFIFO_YUVEntry[YUV_PAGES];

void sySqInit(void)
{
    Uint32 physical;
    Uint32 logical;
    Uint32 offset;
    Uint32 i;

    if ((MMUCR & MMUCR_AT) == MMUCR_AT) {
        for (physical = MAIN_MEM_FIRST, logical = SQ_RAM, offset = 0, i = 0;
             physical + offset < MAIN_MEM_END; offset += PAGE_SIZE, i++) {
            sygSqMmuWorkRAMEntry[i] =
                syMmuAddEntry((void *)(physical + offset),
                              (void *)(logical + offset), SYD_MMU_PAGESIZE_1M);
        }
        for (physical = TA_FIFO, logical = SQ_TA, offset = 0, i = 0;
             physical + offset < YUV_FIFO; offset += PAGE_SIZE, i++) {
            sygSqMmuTAFIFO_POLYEntry[i] =
                syMmuAddEntry((void *)(physical + offset),
                              (void *)(logical + offset), SYD_MMU_PAGESIZE_1M);
        }
        sygSqMmuTAFIFO_YUVEntry[0] = syMmuAddEntry(
            (void *)YUV_FIFO, (void *)SQ_YUV, SYD_MMU_PAGESIZE_1M);
    }
}

void sySqFinish(void)
{
    Uint32 i;

    for (i = 0; i < RAM_PAGES; i++) {
        syMmuDeleteEntry(sygSqMmuWorkRAMEntry[i]);
    }
    for (i = 0; i < POLY_PAGES; i++) {
        syMmuDeleteEntry(sygSqMmuTAFIFO_POLYEntry[i]);
    }
    for (i = 0; i < YUV_PAGES; i++) {
        syMmuDeleteEntry(sygSqMmuTAFIFO_YUVEntry[i]);
    }
}

void *sySqStart(void *dstArray)
{
    Uint32 address = (Uint32)dstArray;
    Uint32 offset;

    if (((address >> AREA_SHIFT) & AREA_MASK) < (MAIN_MEM_END >> AREA_SHIFT)) {
        offset = AREA_OFFSET(address);
        address = SQ_RAM;
    } else {
        offset = AREA_OFFSET(address);
        address = SQ_TA;
    }
    address |= offset;
    return (void *)address;
}

void *sySqEnd(void *sqArray)
{
    Uint32 address = (Uint32)sqArray;
    Uint32 offset = AREA_OFFSET(address);

    if (address < SQ_TA) {
        address = MAIN_MEM_CACHED;
    } else {
        address = TA_FIFO;
    }
    address |= offset;
    return (void *)address;
}
