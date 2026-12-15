#include "archives/gdrom.h"
#include "system.h"
#include "interrupt.h"
#include "input/input.h"
#ifdef DREAMCAST
#include "crash.h"
#endif
#ifdef JGR_SELECTOR
#include "input/peripheral.h"
#endif

extern unsigned char *_BSG_END;

/* the heap ends 8 MiB into cached RAM. it starts past the end of the
 * program's bss, which _BSG_END holds */
#define HEAP_LIMIT 0x8c800000
/* the SH-4's P1 segment: physical memory through the cache, untranslated.
 * ORing it into a physical address gives that address in P1 */
#define P1SEG 0x80000000

enum { GDD_ERR_TRAYOPEND = -23, GDD_ERR_UNITATTENT = -33 };
enum { OPEN_FILES = 8, DIRECTORY_ENTRIES = 1024, CACHE_LINE = 32 };

/* gd_work holds GD_WORK_BASE bytes and GD_HANDLE_BYTES for each open file, as
 * GDFS_WORK_SIZE (sdk/include/shinobi.h) sizes gdFsInit's work area. it gets
 * a spare cache line, for NEXT_CACHE_LINE to align it, as gd_directory does */
#define GD_WORK_BASE 4340
#define GD_HANDLE_BYTES 80
/* gd_directory holds GD_HEADER_ROOM bytes and GD_RECORD_BYTES for each entry.
 * GDFS_DIRREC_SIZE (sdk/include/shinobi.h) gives the header 20 bytes, 4 more
 * than GD_HEADER_ROOM. alignment leaves gd_directory as many spare bytes as it
 * starts into its cache line. every image starts it at least 4 bytes in */
#define GD_HEADER_ROOM 16
#define GD_RECORD_BYTES 44
unsigned char gd_work[GD_WORK_BASE + OPEN_FILES * GD_HANDLE_BYTES + CACHE_LINE];
unsigned char gd_directory[GD_HEADER_ROOM +
                           DIRECTORY_ENTRIES * GD_RECORD_BYTES + CACHE_LINE];

void syHwInit(void);
void syMallocInit(void *start, unsigned size);
void njInitSystem(int mode, int frame, int count);
void syHwInit2(void);
void syRtcInit(void);

/* the start of the cache line after the one holding p. an aligned p still
 * moves a whole line */
#define NEXT_CACHE_LINE(p)                                                     \
    ((void *)(((unsigned)(p) & ~(CACHE_LINE - 1U)) + CACHE_LINE))

void sbInitSystem(int mode, int frame, int count)
{
    void *heap, *work, *directory;
    unsigned size;
    int error;

    set_imask(IMASK_ALL);
    syHwInit();
    heap = NEXT_CACHE_LINE((unsigned)_BSG_END | P1SEG);
    size = HEAP_LIMIT - (unsigned)heap;
    /* startup loops forever here if the heap would start past HEAP_LIMIT */
    if (size & 0x80000000) {
        for (;;) {
        }
    }
    syMallocInit(heap, size);
    njInitSystem(mode, frame, count);
    syHwInit2();
#ifdef JGR_SELECTOR
    pdInitPeripheralEx(MAPLE_ACTIVE_LOGIC, device_map, device_buffers,
                       send_buffer, MAPLE_DEVICES);
#else
    init_peripherals();
#endif
    syRtcInit();
#ifdef DREAMCAST
    crash_watch_start();
#endif
    set_imask(0);

    work = NEXT_CACHE_LINE(gd_work);
    directory = NEXT_CACHE_LINE(gd_directory);
    do {
        error = gdFsInit(OPEN_FILES, work, DIRECTORY_ENTRIES, directory);
        /* GDD_ERR_TRAYOPEND and GDD_ERR_UNITATTENT return to the boot ROM, and
         * any other error tries again */
        if (error == GDD_ERR_TRAYOPEND || error == GDD_ERR_UNITATTENT) {
            sbExitSystem();
            syBtExit();
        }
    } while (error);
}
