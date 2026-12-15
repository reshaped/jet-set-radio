#ifndef JGR_JPEG_SPILL_H
#define JGR_JPEG_SPILL_H

/* the codecs use a JpegSlot, a 4-byte local, only through the macros below.
 * each is a volatile access. under CodeWarrior a slot is two halves, aligned
 * to 2 bytes. a struct can then put one right after an unsigned short */
#ifdef __MWERKS__
typedef struct {
    unsigned short halves[2];
} JpegSlot;
#define JPEG_INDEX(slot) (*(volatile unsigned *)(void *)(slot).halves)
#define JPEG_INT(slot) (*(volatile int *)(void *)(slot).halves)
#define JPEG_ADDRESS(slot) (*(char *volatile *)(void *)(slot).halves)
#else
typedef union {
    volatile unsigned index;
    volatile int number;
    char *volatile address;
} JpegSlot;
#define JPEG_INDEX(slot) ((slot).index)
#define JPEG_INT(slot) ((slot).number)
#define JPEG_ADDRESS(slot) ((slot).address)
#endif

#endif
