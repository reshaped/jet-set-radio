/* the Shinobi libraries */
#ifndef SHINOBI_H
#define SHINOBI_H
#include <machine.h>
#include <sg_xpt.h>

/* the cable in the video connector, as syCblCheckCable reports it */
typedef enum SYE_CBL_CABLE_TAG {
    SYE_CBL_CABLE_VGA = 0,
    SYE_CBL_CABLE_RESERVED = 1,
    SYE_CBL_CABLE_RGB = 2,
    SYE_CBL_CABLE_VBS = 3
} SYE_CBL_CABLE;
SYE_CBL_CABLE syCblCheckCable(void);
/* the broadcast standard kbCfgGetId's record names */
typedef enum SYE_CBL_BROADCAST_TAG {
    SYE_CBL_BROADCAST_NTSC = 0,
    SYE_CBL_BROADCAST_PAL = 1,
    SYE_CBL_BROADCAST_PALM = 2,
    SYE_CBL_BROADCAST_PALN = 3
} SYE_CBL_BROADCAST;
/* the display the video cable and the console's broadcast standard call for */
typedef enum SYE_CBL_TAG {
    SYE_CBL_NTSC = 0,
    SYE_CBL_VGA = 1,
    SYE_CBL_PAL = 2
} SYE_CBL;
SYE_CBL_BROADCAST syCblCheckBroadcast(void);
SYE_CBL syCblCheck(void);
/* leave the program through the boot ROM's exit function. under an app root it
 * calls the boot ROM's function 3 or the code at 0x8c008300 instead.
 * gdFsInitOvl's comment describes an app root */
void syBtExit(void);
/* purge the operand cache, then have the boot ROM check the disc, and
 * return the boot ROM's result */
Sint32 syBtCheckDisc(void);
/* SYS_BT_SYSTEMID, and three calls nothing defines: syBtGetBootSystemID,
 * syBtGetCurrentSystemID and syBtGetSystemIDAddress */
struct tag_SYS_BT_SYSTEMID {
    Sint32 nNo;
    Sint32 nAll;
    Sint8 szProduct[16];
};
typedef struct tag_SYS_BT_SYSTEMID SYS_BT_SYSTEMID;
Sint32 syBtGetBootSystemID(SYS_BT_SYSTEMID *id);
Sint32 syBtGetCurrentSystemID(SYS_BT_SYSTEMID *id);
void syBtGetSystemIDAddress(char **boot, char **current);

/* make the size bytes at heap the heap. heap must be 32-byte aligned, and size
 * 32 or more. size is rounded down to a multiple of 32. the GCC port starts
 * an unaligned heap at the next 32-byte boundary. it takes the bytes it skips
 * out of size */
/* @bug the original starts an unaligned heap at the next 32-byte boundary
 * too. it still takes the rounded size from there. the heap can then end up to
 * 31 bytes past heap + size */
void syMallocInit(void *heap, Uint32 size);
void syMallocFinish(void);
/* store the total number of free bytes in *wholeFreeSize and the size of the
 * largest free block in *biggestFreeBlockSize. both sizes exclude headers */
void syMallocStat(Uint32 *wholeFreeSize, Uint32 *biggestFreeBlockSize);
/* malloc and free under the library's own names. every heap call goes
 * through the interface syMallocChangeIF sets */
void *syMalloc(Uint32 size);
void syFree(void *ptr);

#define NJD_PORT_A0 0
#define NJD_PORT_B0 6
#define NJD_PORT_C0 12
#define NJD_PORT_D0 18

/* port numbers: each connector's controller, and its two expansion sockets */
#define PDD_PORT_A0 0
#define PDD_PORT_A1 1
#define PDD_PORT_A2 2
#define PDD_PORT_B0 6
#define PDD_PORT_B1 7
#define PDD_PORT_B2 8
#define PDD_PORT_C0 12
#define PDD_PORT_C1 13
#define PDD_PORT_C2 14
#define PDD_PORT_D0 18
#define PDD_PORT_D1 19
#define PDD_PORT_D2 20

/* button bits, in a peripheral's on, off, press and release masks */
#define PDD_DGT_TL (1 << 17)
#define PDD_DGT_TR (1 << 16)
#define PDD_DGT_TX (1 << 10)
#define PDD_DGT_TY (1 << 9)
#define PDD_DGT_TZ (1 << 8)
#define PDD_DGT_KR (1 << 7)
#define PDD_DGT_KL (1 << 6)
#define PDD_DGT_KD (1 << 5)
#define PDD_DGT_KU (1 << 4)
#define PDD_DGT_ST (1 << 3)
#define PDD_DGT_TA (1 << 2)
#define PDD_DGT_TB (1 << 1)
#define PDD_DGT_TC (1 << 0)

/* peripheral IDs: a standard controller, by its buttons and axes, and a
 * keyboard */
#define PDD_DEV_CONTROLLER 0x000f06fe
#define PDD_DEV_KEYBOARD 0x01020000

/* the analog bits of a peripheral's support: the triggers r and l, and the
 * axes x1 to y2. the peripheral server reads each only where its bit is
 * set */
#define PDD_DEV_SUPPORT_AY2 (1 << 21)
#define PDD_DEV_SUPPORT_AX2 (1 << 20)
#define PDD_DEV_SUPPORT_AY1 (1 << 19)
#define PDD_DEV_SUPPORT_AX1 (1 << 18)
#define PDD_DEV_SUPPORT_AL (1 << 17)
#define PDD_DEV_SUPPORT_AR (1 << 16)

/* device type bits in PDS_PERIPHERALINFO's type: Kaede's KDD_FUNC_ bits,
 * under other names */
#define PDD_DEVTYPE_CONTROLLER (1 << 0)
#define PDD_DEVTYPE_STORAGE (1 << 1)
#define PDD_DEVTYPE_LCD (1 << 2)
#define PDD_DEVTYPE_TIMER (1 << 3)
#define PDD_DEVTYPE_ARGUN (1 << 5)
#define PDD_DEVTYPE_KEYBOARD (1 << 6)

/* a port device's description of itself, the KDS_DEVICEINFO record with its
 * function bits as type */
typedef struct PDS_PERIPHERALINFO {
    Uint32 type;
    Uint32 reserved[3];
    Uint8 is_root;
    Uint8 area_code;
    Uint8 connector_dir[2];
    char product_name[32];
    char license[64];
    Uint16 stdby_pow;
    Uint16 max_pow;
} PDS_PERIPHERALINFO;

/* a port's state, as pdExecPeripheralServer last updated it. an expansion
 * socket's port takes only its name, info and old. on a connector's controller
 * port, press holds the buttons that went down since the update before. release
 * holds those that went up, and old holds that update's on */
typedef struct PDS_PERIPHERAL {
    Uint32 id;
    Uint32 support;
    Uint32 on;
    Uint32 off;
    Uint32 press;
    Uint32 release;
    Uint16 r, l;
    Sint16 x1, y1, x2, y2;
    char *name;
    void *extend;
    Uint32 old;
    struct PDS_PERIPHERALINFO *info;
} PDS_PERIPHERAL;
void pdExecPeripheralServer(void);

/* nothing defines njGetPeripheral or njPrintPeripheralInfo */
typedef PDS_PERIPHERAL NJS_PERIPHERAL;
const NJS_PERIPHERAL *njGetPeripheral(Uint32 port);
void njPrintPeripheralInfo(Int loc, Uint32 port);

/* under active logic a pressed button's bit is set, and under negative logic
 * clear */
#define PDD_PLOGIC_ACTIVE 0
/* set the button logic and clear every port's state. then start Kaede with the
 * receive and send buffers, unless either is null */
void pdInitPeripheral(Sint32 logic, void *recvbuf, void *sendbuf);
void pdExitPeripheral(void);
const PDS_PERIPHERAL *pdGetPeripheral(Uint32 port);
const PDS_PERIPHERALINFO *pdGetPeripheralInfo(Uint32 port);

/* a port's error code, from its response in the last frame the peripheral
 * server read */
#define PDD_ERR_OK 0x00000000
#define PDD_ERR_RETRY 0xff0000fc
#define PDD_ERR_GENERIC 0xff000000
Sint32 pdGetPeripheralError(Uint32 port);

/* pdSetMode and pdGetMode set and read Kaede's KDD_MODE_DEVENDIAN. under
 * PDD_MODE_TYPE_A, the peripheral server rearranges a controller's support
 * bits */
#define PDD_MODE_TYPE_A 1
void pdSetMode(Sint32 mode);
Sint32 pdGetMode(void);

/* the CPU timer unit: timer 0 counts from syTmrInit, timer 1 raises a one-shot
 * interrupt, and timer 2 is the general-purpose timer. a SY_TMR_CLOCK selects
 * the peripheral clock divided by 4, 16, 64, 256 or 1024 */
#define SYD_TMR_CLOCK_P4 0
#define SYD_TMR_CLOCK_P16 1
#define SYD_TMR_CLOCK_P64 2
#define SYD_TMR_CLOCK_P256 3
#define SYD_TMR_CLOCK_P1024 4
#define SYD_TMR_ERR_OK 0
#define SYD_TMR_ERR_EXIST (-1)
typedef Uint16 SY_TMR_CLOCK;
void syTmrInit(void);
/* the ticks of timer 0 since syTmrInit, modulo 2^32 */
Uint32 syTmrGetCount(void);
Uint32 syTmrDiffCount(Uint32 count1, Uint32 count2);
/* the microseconds in count ticks of timer 0, rounded down. a tick is 1.28
 * microseconds: 64 cycles of the 50 MHz peripheral clock. the result wraps
 * only where it passes 32 bits */
Uint32 syTmrCountToMicro(Uint32 count);
Uint32 syTmrMicroToCount(Uint32 micro);
void syTmrGenStart(void);
void syTmrGenStop(void);
/* make func(arg) timer 2's underflow handler, and leave the timer running or
 * stopped as it was. the handler stops the timer before it calls func. with
 * no func, start the timer, wait here for the underflow and stop it */
void syTmrGenSetInt(void (*func)(void *), void *arg);
void syTmrGenCancelInt(void);
void syTmrGenSetClock(SY_TMR_CLOCK clock);
/* set timer 2's count so that syTmrGenGetCount reads count - 1, and leave the
 * timer running or stopped as it was */
void syTmrGenSetCount(Uint32 count);
/* timer 2's reading, which rises by one with each tick */
Uint32 syTmrGenGetCount(void);
Uint32 syTmrGenMicroToCount(Uint32 micro, SY_TMR_CLOCK clock);
Uint32 syTmrGenCountToMicro(Uint32 count, SY_TMR_CLOCK clock);
Uint32 syTmrGenDiffCount(Uint32 count1, Uint32 count2);
/* syTmrInt1SetEx at SYD_TMR_CLOCK_P64 */
Sint32 syTmrInt1Set(Uint32 count, void (*func)(void *), void *arg);
void syTmrInt1Cancel(void);
/* start timer 1 counting down from count at clock, to call func(arg) at its
 * underflow, and return SYD_TMR_ERR_OK. with no func, wait here for the
 * underflow and stop the timer. while timer 1 runs, it returns
 * SYD_TMR_ERR_EXIST and changes nothing */
Sint32 syTmrInt1SetEx(Uint32 count, void (*func)(void *), void *arg,
                      SY_TMR_CLOCK clock);

typedef struct _SYS_RTC_DATE {
    Uint16 year;
    Uint8 month;
    Uint8 day;
    Uint8 hour;
    Uint8 minute;
    Uint8 second;
    Uint8 dayofweek; /* 0 for Sunday */
    Uint8 ageofmoon; /* whole days since a new moon */
} SYS_RTC_DATE;
/* read the clock's count of seconds, chain syRtcExecServer to the vertical
 * blank to keep the count current, and return 0 */
Sint32 syRtcInit(void);
void syRtcFinish(void);
/* read the clock twice, and take the reading as the server's count when both
 * agree */
void syRtcExecServer(void);
/* store the count's date in *date, with its day of the week and the moon's age.
 * return the server mode, as syRtcGetStat does. under RTC_STAT_DIRECT the call
 * reads the count from the clock. otherwise the count is the one the server
 * keeps */
Sint32 syRtcGetDate(SYS_RTC_DATE *date);
/* set the clock to date. it returns 0 when the clock reads back date or a
 * second later, and -1 otherwise */
Sint32 syRtcSetDate(const SYS_RTC_DATE *date);
/* set the server mode, the RTC_STAT_ bits that syRtcGetStat returns */
void syRtcSetServerMode(Sint32 mode);
Sint32 syRtcGetStat(void);
/* the server mode's bits. under RTC_STAT_DIRECT, syRtcGetDate reads the clock
 * itself, and syRtcExecServer skips its two readings. under
 * RTC_STAT_FULL_READ, syRtcExecServer reads the clock as syRtcGetDate does
 * under RTC_STAT_DIRECT. under RTC_STAT_LOG, every reading of the clock logs
 * both of its halves */
#define RTC_STAT_DIRECT 1
#define RTC_STAT_FULL_READ 2
#define RTC_STAT_LOG 8
/* 1, 0 or -1 as date1 is later than, the same as or earlier than date2 */
Sint32 syRtcCompareDate(const SYS_RTC_DATE *date1, const SYS_RTC_DATE *date2);
/* convert between a date and a count of seconds since the start of 1950 */
void syRtcDateToCount(const SYS_RTC_DATE *date, Uint32 *count);
void syRtcCountToDate(Uint32 count, SYS_RTC_DATE *date);

/* fibers. nothing defines these calls */
struct sy_fiber {
    void *sp;
    void *data;
};
Sint32 syFbrInit(struct sy_fiber *table, Sint32 count);
struct sy_fiber *syFbrCreateFiber(void *stack, Uint32 size,
                                  void (*func)(void *), void *data);
struct sy_fiber *syFbrConvertThreadToFiber(void *data);
Sint32 syFbrDeleteFiber(struct sy_fiber *fiber);
struct sy_fiber *syFbrGetCurrentFiber(void);
void *syFbrGetFiberData(void);
Sint32 syFbrSetIntStack(void *stack);
void syFbrSwitchToFiber(struct sy_fiber *fiber);
void syFbrDelayedSwitchToFiber(struct sy_fiber *fiber);
struct sy_fiber *syFbrGetTblPtr(int index);
Sint32 syFbrGetMaxFiber(void);
void *syFbrGetSp(struct sy_fiber *fiber);
void *syFbrGetData(struct sy_fiber *fiber);
void syFbrSetSp(struct sy_fiber *fiber, void *sp);
void syFbrSetData(struct sy_fiber *fiber, void *data);
void *syFbrGet_fib_sp(int index);
void syFbrDumpTable(void);
void *syFbrCreateFiberMain(void *stack, Sint32 size, void (*func)(void *),
                           void *data);

/* purge the operand cache, set CCR to form and invalidate both caches. it
 * must run uncached, so syCacheInit calls it through its P2 address */
void syCacheInit_P2_(Uint32 form);
/* purge every operand cache line: write it back, then invalidate it. with
 * CCR.ORA set, entries 128 to 255 and 384 to 511 hold the cache's RAM. the
 * purge leaves them as they are */
void syCachePurgeAll(void);
/* invalidate the instruction cache. the function must run uncached, so
 * syCacheICI calls it through its P2 address */
void syCacheICI_P2_(void);
#define syCacheICI() ((void (*)(void))(0xa0000000 | (Uint32)syCacheICI_P2_))()
/* invalidate the operand cache, writing nothing back. it must run uncached,
 * from P2 */
void syCacheOCI_P2_(void);
/* syCacheOCBP purges the operand cache lines over size bytes at address.
 * syCacheOCBI only invalidates them, and syCacheOCWB only writes them back.
 * a size of 0 does nothing */
void syCacheOCBP(void *address, Uint32 size);
void syCacheOCBI(void *address, Uint32 size);
void syCacheOCWB(void *address, Uint32 size);
/* prefetch the operand cache lines over size bytes at address. syCachePREF_s
 * takes address as a line's own. size must be above 0. each call tests its
 * count of lines only after a decrement. so where size covers no line, the
 * original prefetches 2^32 of them. the GCC port returns at once for a size
 * of 0 */
void syCachePREF(void *address, Uint32 size);
void syCachePREF_s(void *address, Uint32 size);
/* store value at address, allocating its line without reading it */
void syCacheMOVCAL(void *address, Uint32 value);
/* the operand cache's RAM, eight pages of 1 KB, which these hand out in order.
 * syCacheAllocCacheRAM stores the next free page's address in *address and
 * hands out pages pages from there. it does nothing for a run past the eighth
 * page. syCacheFreeCacheRAM is meant to take back the last page handed out */
/* @bug syCacheAllocCacheRAM also does nothing for a run that ends on the
 * eighth page, though that run fits. so at most seven pages are ever out.
 *
 * syCacheFreeCacheRAM compares each page's byte offset with the address's
 * page number. so only an address in the first page can take one back. even
 * that fails once any request has reached the page after the last one out.
 * any other call takes back nothing */
void syCacheAllocCacheRAM(void **address, Sint32 pages);
void syCacheFreeCacheRAM(void *address);

/* the CPU's exception and interrupt entry. syIntInit copies an exception stub
 * to VBR + 0x100 and VBR + 0x400. it copies an interrupt stub to VBR + 0x600.
 * each stub jumps to the master handler, which saves every register. the master
 * calls the handler USER_VECT holds for the event's code */

/* syIntInit's modes. under SYD_INT_MODE_INTSTACK, exceptions and interrupts
 * run on a stack of their own, whose top is stack. the outermost one moves
 * R15 to stack, and each one nested in it pushes below. that stack must stay
 * valid while they can arrive. under any other mode they run on the
 * interrupted stack, and stack goes unread */
#define SYD_INT_MODE_LOCALSTACK 0x00000000
#define SYD_INT_MODE_INTSTACK 0x80000000
/* install the stubs and mode's master handler, and invalidate the
 * instruction cache, with every interrupt masked. then restore the mask,
 * make syIntBrkRteRte the handler of every code from 0x40 to 0x800, and
 * clear SR.BL */
void syIntInit(Uint32 mode, void *stack);
/* set the interrupt mask to level, 0 to 15, and clear SR.BL */
void syIntEnableInt(Uint32 level);
/* the handler syIntInit gives every code. it first passes the code to
 * syIntChkDump. for code 0x300, 0x340, 0x380 or 0x3c0, that prints the
 * registers over a serial port. each such report ends in a wait for a '\r'. the
 * handler then restores the registers as the event left them, and jumps to
 * 0xac000010. under DREAMCAST, syIntChkDump hands every code to
 * crash_interrupt, which never returns */
void syIntBrkRteRte(void);
/* the word that holds the handler of code, an exception or interrupt code.
 * codes run 0x20 apart, and their words 4 bytes apart, with code 0x200's at
 * VBR + 0x200. the master handler calls the handler with code in R4. code
 * must be signed. a code below 0x200 gives a negative offset, which the
 * master shifts arithmetically. an unsigned shift reaches another word */
#define USER_VECT(code)                                                        \
    (*(Uint32 *)((Uint32)get_vbr() + 0x200 + (((code) - 0x200) >> 3)))
/* the interrupt codes of timer 1's and timer 2's underflows */
#define SYD_INT_EVENT_TUNI1 0x420
#define SYD_INT_EVENT_TUNI2 0x440

/* the backup library: memory cards in eight drives, the two expansion sockets
 * of each controller port. a call that reads or writes a card queues a
 * command on its drive and returns BUD_ERR_OK. while the drive runs a
 * command, such a call returns BUD_ERR_BUSY and queues nothing. the drive's
 * fiber runs the command under buExecServer. buGetLastError and the
 * completion callback then give its result. a command that returns
 * BUD_ERR_NO_DISK unmounts its drive */
typedef struct {
    Uint16 year;
    Uint8 month;
    Uint8 day;
    Uint8 hour;
    Uint8 minute;
    Uint8 second;
    Uint8 dayofweek;
} BUS_TIME;

typedef struct {
    Uint8 volume[32];
    Uint16 total_blocks;
    Uint16 total_user_blocks;
    Uint16 free_blocks;
    Uint16 free_user_blocks;
    Uint16 total_exe_blocks;
    Uint16 free_exe_blocks;
    Uint16 block_size;
    Uint16 icon_no;
    BUS_TIME time;
} BUS_DISKINFO;

typedef struct {
    Uint32 filesize;
    Uint16 blocks;
    Uint8 type;
    Uint8 copyflag;
    Uint16 headerofs;
    BUS_TIME time;
} BUS_FILEINFO;

typedef void (*BU_INITCALLBACK)(void);
typedef Sint32 (*BU_COMPLETECALLBACK)(Sint32 drive, Sint32 op, Sint32 status,
                                      Uint32 param);
typedef Sint32 (*BU_PROGRESSCALLBACK)(Sint32 drive, Sint32 op, Sint32 count,
                                      Sint32 max);

/* file types: a data file, or the card's executable file */
#define BUD_FILETYPE_NORMAL 0
#define BUD_FILETYPE_EXECUTABLE 1

/* buStat's results */
#define BUD_STAT_READY 0x00000000
#define BUD_STAT_BUSY 0xffffffff
/* a command's operation, as the callbacks get it */
#define BUD_OP_NOP 0x00000000
#define BUD_OP_MOUNT 0x00000001
#define BUD_OP_UNMOUNT 0x00000002
#define BUD_OP_FORMATDISK 0x00000003
#define BUD_OP_CLOSEFILE 0x00000004
#define BUD_OP_READFILE 0x00000005
#define BUD_OP_WRITEFILE 0x00000006
#define BUD_OP_DELETEFILE 0x00000007
#define BUD_OP_RENAMEFILE 0x00000008
#define BUD_OP_DEFRAGDISK 0x00000009
#define BUD_OP_SETFILEATTR 0x0000000a
#define BUD_OP_LOADFILE 0x0000000b
#define BUD_OP_SAVEFILE 0x0000000c
#define BUD_OP_SAVEEXECFILE 0x0000000d
#define BUD_OP_LOADFILEEX 0x0000000e
#define BUD_OP_READIMAGE 0x0000000f
#define BUD_OP_WRITEIMAGE 0x00000010
#define BUD_OP_DELETEFILEEX 0x00000011
#define BUD_OP_CONNECT 0x00000012
#define BUD_OP_REWRITEEXECFILE 0x00000014
#define BUD_ERR_OK 0x00000000
#define BUD_ERR_BUSY 0xffffffff
#define BUD_ERR_INVALID_PARAM 0xffffff00
/* errors in a card, a file or a backup file image */
#define BUD_ERR_ILLEGAL_DISK 0xffffff81
#define BUD_ERR_UNKNOWN_DISK 0xffffff83
#define BUD_ERR_NO_DISK 0xffffff01
#define BUD_ERR_UNFORMAT 0xffffff03
#define BUD_ERR_DISK_FULL 0xffffff04
#define BUD_ERR_FILE_NOT_FOUND 0xffffff05
#define BUD_ERR_FILE_EXIST 0xffffff06
#define BUD_ERR_CANNOT_OPEN 0xffffff07
#define BUD_ERR_CANNOT_CREATE 0xffffff08
#define BUD_ERR_EXECFILE_EXIST 0xffffff09
#define BUD_ERR_CANNOT_DELETE 0xffffff0a
#define BUD_ERR_ACCESS_DENIED 0xffffff0b
#define BUD_ERR_VERIFY 0xffffff10
#define BUD_ERR_WRITE_ERROR 0xffffff40
#define BUD_ERR_FILE_BROKEN 0xffffff41
#define BUD_ERR_BUPFILE_CRC 0xffffff20
#define BUD_ERR_BUPFILE_ILLEGAL 0xffffff21
#define BUD_ERR_GENERIC 0xffff0000
/* what a completion or progress callback returns. the library never reads
 * it */
#define BUD_CBRET_OK 0x00000000

/* the drives in port A's two sockets, and buInit's drive mask for all eight */
#define BUD_DRIVE_A1 0
#define BUD_DRIVE_A2 1
#define BUD_USE_DRIVE_ALL 0xff

/* buInit's capacities, for cards of 128 KB to 1 MB. each counts the blocks a
 * drive caches: the system block, the FAT blocks and the directory blocks.
 * BUM_WORK_SIZE is the work buInit takes. each drive gets 512 bytes for each
 * block, after a gap of BUD_WORK_GAP bytes */
#define BUD_CAPACITY_128KB (1 + 1 + 13)
#define BUD_CAPACITY_256KB (1 + 2 + 30)
#define BUD_CAPACITY_512KB (1 + 4 + 60)
#define BUD_CAPACITY_1MB (1 + 8 + 113)
#define BUD_WORK_GAP 32
/* drive_count is the number of set bits in buInit's mask. the macro
 * evaluates it twice */
#define BUM_WORK_SIZE(capacity, drive_count)                                   \
    (((capacity) * (drive_count) * 512) + (BUD_WORK_GAP * (drive_count)))

/* a save's flags. BUD_FLAG_VERIFY reads the file back after saving it. the
 * flags' low byte becomes the file's copyflag, which BUD_FLAG_COPYDISABLE
 * sets to 0xff */
#define BUD_FLAG_VERIFY 0x80000000
#define BUD_FLAG_COPYDISABLE 0x000000ff

#define BUD_VISUALTYPE_NONE 0
#define BUD_VISUALTYPE_C 3
typedef struct {
    char vms_comment[18]; /* at most 16 characters, then a NUL */
    char btr_comment[34]; /* at most 32 characters, then a NUL */
    Uint8 game_name[16];
    void *icon_palette;
    void *icon_data;
    Uint16 icon_num;
    Uint16 icon_speed;
    void *visual_data;
    Uint16 visual_type;
    Uint16 reserved;
    void *save_data;
    Uint32 save_size;
} BUS_BACKUPFILEHEADER;

/* start the library on the drives drive_mask names, a bit for each, and call
 * func. capacity is a BUD_CAPACITY_ value. work is BUM_WORK_SIZE bytes for the
 * drives' caches, or null for buMountDisk to give each drive its own. it
 * returns BUD_ERR_OK. func runs with every interrupt masked. it clears the
 * completion and progress callbacks and their parameter before it calls func */
Sint32 buInit(Sint32 capacity, Sint32 drive_mask, void *work,
              BU_INITCALLBACK func);
/* stop buExecServer, clear every drive's command and return vmsfs_exit's
 * result. while any drive runs a command, it returns BUD_ERR_BUSY and changes
 * nothing */
Sint32 buExit(void);
/* the library's server. buInit has Kaede call it at the end of each frame's
 * Maple DMA, as its handler 20. it gives each drive's fiber a turn at its
 * command. then it queues a mount for each card inserted since its last call.
 * it reports each card removed to the completion callback as BUD_OP_UNMOUNT. a
 * mount or a report waits while its drive runs a command. after a buInit
 * without work, it queues a connect in place of a mount. the caller then mounts
 * the card with buMountDisk */
void buExecServer(void);
Uint32 buGetVersion(void);
void buSetCompleteCallback(BU_COMPLETECALLBACK func);
void buSetProgressCallback(BU_PROGRESSCALLBACK func);
void buSetCallbackParam(Uint32 param);
/* have func get each message the file system prints. the message lies in a
 * buffer the next print reuses, so func must copy any text it keeps */
void buSetPrintFunc(void (*func)(const char *str));
void buSetRetryCount(Sint32 count);
Sint32 buIsReady(Sint32 drive);
Sint32 buStat(Sint32 drive);
Sint32 buGetLastError(Sint32 drive);
Sint32 buMount(Sint32 drive);
Sint32 buRemount(Sint32 drive);
Sint32 buUnmount(Sint32 drive);
/* give drive a work area of size bytes at addr. return vmsfs_setwork's error on
 * failure. otherwise queue the mount and return buMount's result */
Sint32 buMountDisk(Sint32 drive, void *addr, Sint32 size);
Sint32 buUnmountDisk(Sint32 drive);
Sint32 buIsFormat(Sint32 drive);
Sint32 buFormatDisk(Sint32 drive, const Uint8 *volume, Sint32 icon,
                    const BUS_TIME *time, Uint32 flag);
Sint32 buGetDiskInfo(Sint32 drive, BUS_DISKINFO *info);
Sint32 buGetDiskFree(Sint32 drive, Sint32 type);
Sint32 buDefragDisk(Sint32 drive, void *work);
Sint32 buFindFirstFile(Sint32 drive, char *fname);
Sint32 buFindNextFile(Sint32 drive, char *fname);
Sint32 buFindFirstFileEx(Sint32 drive, char *fname, BUS_FILEINFO *finfo);
Sint32 buFindNextFileEx(Sint32 drive, char *fname, BUS_FILEINFO *finfo);
Sint32 buFindExecFile(Sint32 drive, char *fname);
Sint32 buIsExistFile(Sint32 drive, const char *fname);
Sint32 buGetFileInfo(Sint32 drive, const char *fname, BUS_FILEINFO *finfo);
Sint32 buGetFileSize(Sint32 drive, const char *fname);
Sint32 buLoadFile(Sint32 drive, const char *fname, void *buf, Uint32 nblock);
/* queue a read of fname's 512-byte blocks from block start, nblock of them,
 * into buf. an nblock of 0 reads to the file's end. start + nblock must not
 * pass the file's end */
Sint32 buLoadFileEx(Sint32 drive, const char *fname, void *buf, Uint32 start,
                    Uint32 nblock);
Sint32 buSaveFile(Sint32 drive, const char *fname, const void *buf,
                  Uint32 nblock, BUS_TIME *time, Uint32 flag);
Sint32 buSaveExecFile(Sint32 drive, const char *fname, const void *buf,
                      Uint32 nblock, BUS_TIME *time, Uint32 flag);
Sint32 buRewriteExecFile(Sint32 drive, const char *fname, const void *buf,
                         Uint32 start, Uint32 nblock);
Sint32 buDeleteFile(Sint32 drive, const char *fname);
Sint32 buDeleteFileEx(Sint32 drive, const char **fname, Sint32 nfiles);
Sint32 buRenameFile(Sint32 drive, const char *from, const char *to);
Sint32 buSetFileAttr(Sint32 drive, const char *fname, Uint16 hdrofs,
                     Uint8 copyflag);
/* build a backup file image in buf from hdr, and return its size in blocks. buf
 * must hold the blocks that buCalcBackupFileSize counts for hdr's icon_num,
 * visual_type and save_size. zeros fill the rest of the last block. an
 * icon_num of 0 or above 3 returns BUD_ERR_INVALID_PARAM, with buf unwritten.
 * so does a visual_type past BUD_VISUALTYPE_C, a null icon_palette or
 * icon_data, or a null visual_data with a picture. the image's size before
 * its padding must fit a Uint32. the GCC port returns BUD_ERR_INVALID_PARAM
 * for one that doesn't, and for a save_size above 0 with a null save_data */
/* @bug for a null save_data, the original writes a save_size of 0 into the
 * image. it still counts and copies hdr's save_size bytes, from address 0 to
 * the image's start */
Sint32 buMakeBackupFileImage(void *buf, const BUS_BACKUPFILEHEADER *hdr);
/* the blocks that inum icons, a picture of type vtype and size bytes of data
 * take, or BUD_ERR_INVALID_PARAM for an inum of 0 or above 3, or a vtype past
 * BUD_VISUALTYPE_C. the total must fit a Uint32. the GCC port returns
 * BUD_ERR_INVALID_PARAM for one that doesn't */
Sint32 buCalcBackupFileSize(Uint32 inum, Uint32 vtype, Uint32 size);
/* fill hdr from the image at buf, with pointers into buf for its parts, and
 * return BUD_ERR_OK. hdr's vms_comment and btr_comment take the image's 16 and
 * 32 bytes, spaces kept, then a NUL. its game_name takes the image's 16 bytes,
 * with no NUL. buf must hold the image up to its padding. it must be
 * writable despite its const: the CRC check zeros the image's CRC while it
 * runs. an icon_num outside 1 to 3 returns BUD_ERR_BUPFILE_ILLEGAL, with hdr
 * unchanged. so does a visual_type past BUD_VISUALTYPE_C, or an image past
 * 0xe1000 bytes. a CRC that doesn't match returns BUD_ERR_BUPFILE_CRC with hdr
 * filled */
Sint32 buAnalyzeBackupFileImage(BUS_BACKUPFILEHEADER *hdr, const void *buf);
/* the CRC-16 of the size bytes at buf: polynomial 0x1021, most significant bit
 * first, from 0 */
Uint16 buCalcCRC(const void *buf, Uint32 size);
/* empty the Kaede handler slot buInit gave buExecServer. the caller must then
 * call buExecServer itself for commands to run */
void buDisableServer(void);

/* the boot ROM's console record. kbCfgIni calls the boot ROM's console service
 * 0, and returns 0 on success. kbCfgGetId returns the record's address. bytes 0
 * and 1 are the individual ID's check bytes, and the ID starts at byte 2. bytes
 * 10 to 12 are the country, default language and broadcast standard. bytes 16
 * to 23 are the console settings */
Sint32 kbCfgIni(Sint32 which);
void *kbCfgGetId(void);

/* the boot ROM's flash memory services, which sg_fl.h declares too, with
 * their contracts */
typedef struct SYS_BT_FL_BLK_INFO {
    Sint32 fmaddr;
    Sint32 size;
} SY_BT_FL_BLKINFO;
Sint32 syBtFlGetInfo(Sint32 part, SY_BT_FL_BLKINFO *info);
Sint32 syBtFlRead(Sint32 address, void *buffer, Sint32 size);
Sint32 syBtFlWrite(Sint32 address, void *buffer, Sint32 size);
Sint32 syBtFlDeleteSct(Sint32 address);

/* the flash memory manager, which sg_fm.h declares too, with its contracts.
 * each macro here is one of sg_fm.h's under another name */
#define FMD_DATA_BYTES 60 /* FMD_PKT_NRM_DSIZE */
#define FMD_READ_FAILED (-1) /* FMD_ERR_READ */
#define FMD_WRITE_FAILED (-2) /* FMD_ERR_WRITE */
#define FMD_ERASE_FAILED (-3) /* FMD_ERR_DELETE */
#define FMD_BAD_CRC (-4) /* FMD_ERR_DATA */
#define FMD_NO_PACKET (-5) /* FMD_ERR_BLKADR */
#define FMD_WRONG_TYPE (-6) /* FMD_ERR_TYPE */
#define FMD_BAD_PARTITION (-7) /* FMD_ERR_BADBLK */
#define FMD_BAD_HEADER (-8) /* FMD_ERR_FMTERR */
#define FMD_REQUEST_PENDING (-9) /* FMD_ERR_BUSY */
#define FMD_NOT_OPEN (-11) /* FMD_ERR_INIT */
#define FMD_WRITABLE 0 /* FMD_TYPE_NORMAL */
#define FMD_PROTECTED 1 /* FMD_TYPE_PROTECT */
#define FMD_STAT_NONE 0 /* FMD_STAT_IDLE */
#define FMD_STAT_COMPLETE 1
#define FMD_STAT_RUNNING 2 /* FMD_STAT_BUSY */
#define FMD_STAT_ERR 3
Sint32 fmMngInit(Sint32 bank, void *workspace);
Sint32 fmMngFormat(Sint32 format);
Sint32 fmMngRead(Sint32 offset, void *buf);
Sint32 fmMngWrite(Sint32 offset, void *buf);
Sint32 fmMngExecServer(void);
Sint32 fmMngGetErr(void);
void fmMngFinish(void);
Sint32 fmMngRefresh(void);
Sint32 fmMngGetFree(void);
Uint32 fmcalccrc(Sint32 size, const Uint8 *data);

#define SYD_BT_CFG_OK 0
#define SYD_BT_CFG_ERR (-1)
/* syBtCfgSet's permits. SYD_BT_CFGINI reads the settings from the flash.
 * each other permit is a bit that names settings bytes to write to it */
#define SYD_BT_CFGINI 0x00
#define SYD_BT_CFGWRT_AT 0x01 /* byte 7 */
#define SYD_BT_CFGWRT_SM 0x02 /* byte 6 */
#define SYD_BT_CFGWRT_LG 0x04 /* byte 5 */
#define SYD_BT_CFGWRT_GM 0x08 /* byte 4 */
#define SYD_BT_CFGWRT_TM 0x10 /* bytes 0 to 3 */
/* the bytes of syBtCfgSet's work area */
#define SYD_BT_CFG_WORKSIZE 0x4000
/* read or write the console settings, which the flash memory manager keeps in
 * packet 5 of bank 2. the manager opens the bank in work, and formats it
 * first where its header is wrong. SYD_BT_CFGINI copies the packet's eight
 * bytes into the record's settings. any other permit copies the record's
 * bytes its bits name into the packet, and writes the packet back. the bank
 * stays open, so work must last until fmMngFinish. it returns SYD_BT_CFG_OK,
 * or SYD_BT_CFG_ERR when the manager fails */
Sint32 syBtCfgSet(Sint32 permit, void *work);

/* the console's sound setting, stereo or mono, read and written through
 * syBtCfgSet with the work area given to syCfgInit */
#define SYD_CFG_STEREO 0x00
#define SYD_CFG_MONO 0x01
#define SYD_CFG_OK SYD_BT_CFG_OK
#define SYD_CFG_NG SYD_BT_CFG_ERR
/* give the settings calls work, for syBtCfgSet: SYD_BT_CFG_WORKSIZE bytes,
 * 4-byte aligned. work must last while the flash memory manager has it open,
 * until fmMngFinish. a null work returns SYD_CFG_NG. syCfgExit takes work from
 * the settings calls, but not from the manager */
Sint32 syCfgInit(void *work);
Sint32 syCfgExit(void);
Sint32 syCfgSetSoundMode(Sint32 mode);
Sint32 syCfgGetSoundMode(Sint32 *mode);
/* the console's language, from the settings through syBtCfgSet. where the
 * settings have none, it comes from the record's default language */
#define SYD_CFG_JAPANESE 0
#define SYD_CFG_ENGLISH 1
#define SYD_CFG_GERMAN 2
#define SYD_CFG_FRENCH 3
#define SYD_CFG_SPANISH 4
#define SYD_CFG_ITALIAN 5
Sint32 syCfgGetLanguage(Sint32 *language);
/* the record's country, default language and broadcast standard, each an ASCII
 * digit. each call below first stores its default, the digit '0' for Japan,
 * Japanese or NTSC. it leaves the default where the record can't be read. a
 * null argument returns SYD_CFG_NG with nothing stored */
#define SYD_CFG_JAPAN 0x30
#define SYD_CFG_D_JAPANESE 0x30
#define SYD_CFG_NTSC 0x30
Sint32 syCfgGetCountryCode(Sint32 *country);
Sint32 syCfgGetDefaultLanguage(Sint32 *language);
Sint32 syCfgGetBroadcastType(Sint32 *broadcast);
/* copy the console's individual ID, the record's SYD_CFG_IID_SIZE bytes from
 * byte 2, to id. it returns SYD_CFG_IID_OK when the record's check bytes
 * match the ID, and SYD_CFG_IID_CHKERR when they don't. a null id returns
 * SYD_CFG_IID_NG */
#define SYD_CFG_IID_NG 0
#define SYD_CFG_IID_OK 1
#define SYD_CFG_IID_CHKERR 2
#define SYD_CFG_IID_SIZE 6
Sint32 syCfgGetIndividualID(Sint8 *id);

#include <sg_sd.h>

/* a GD-ROM file handle */
typedef struct GDS_FS_HANDLE *GDFS;
typedef struct GDS_FS_DIRREC_TBL *GDFS_DIRREC;
typedef void (*GDFS_ERRFUNC)(void *obj, Sint32 err);
typedef void (*GDFS_FUNC)(void *obj);
#define GDD_ERR_OK 0
#define GDD_ERR_INIT (-1)
#define GDD_ERR_RESET (-2)
#define GDD_ERR_LIBOV (-3)
#define GDD_ERR_MOUNT (-4)
#define GDD_ERR_DISC (-5)
#define GDD_ERR_NOTFOUND (-8)
#define GDD_ERR_NOHNDL (-9)
#define GDD_ERR_ILLHNDL (-10)
#define GDD_ERR_NOTDIR (-11)
#define GDD_ERR_DIROVER (-12)
#define GDD_ERR_BUSY (-13)
#define GDD_ERR_32ALIGN (-14)
#define GDD_ERR_SIZE (-15)
#define GDD_ERR_SEEK (-16)
#define GDD_ERR_OFS (-17)
#define GDD_ERR_ILLTMODE (-18)
#define GDD_ERR_READ (-19)
#define GDD_ERR_NOTREAD (-20)
#define GDD_ERR_TOUT (-21)
#define GDD_ERR_TRAYOPEND (-23)
#define GDD_ERR_SIZEOVER (-24)
#define GDD_ERR_FATAL (-25)
#define GDD_ERR_UNDEF (-26)
#define GDD_ERR_NOERR (-27)
#define GDD_ERR_RECOVER (-28)
#define GDD_ERR_NOTREADY (-29)
#define GDD_ERR_MEDIA (-30)
#define GDD_ERR_HWARE (-31)
#define GDD_ERR_ILLREQ (-32)
#define GDD_ERR_UNITATTENT (-33)
#define GDD_ERR_PROTECT (-34)
#define GDD_ERR_ABORT (-35)
#define GDD_ERR_NOREADABLE (-36)
#define GDD_ERR_CHECKBUSY (-37)
/* request states of a file handle, and drive states */
#define GDD_STAT_IDLE 0
#define GDD_STAT_COMPLETE 1
#define GDD_STAT_READ 2
#define GDD_STAT_SEEK 3
#define GDD_STAT_BUSY 4
#define GDD_STAT_ERR 5
#define GDD_STAT_FATAL 6
#define GDD_STAT_CONTINUE 7
#define GDD_STAT_UNDEF 8
#define GDD_DRVSTAT_CANTREAD (-1)
#define GDD_DRVSTAT_BUSY 0x00
#define GDD_DRVSTAT_OPEN 0x06
#define GDD_FS_SCTSIZE 2048
#define GDD_FS_FNAMESIZE (30 + 1) /* a file name's bytes, with its NUL */
/* the directory bit of a directory entry's flags */
#define GDD_FF_DIRECTORY 0x02
#define GDD_FS_TMODE_CPU 0
#define GDD_FS_TMODE_DMA 1
#define GDD_FS_TRANS_READY 0
#define GDD_FS_TRANS_BUSY 1
#define GDD_FS_TRANS_COMPLETE 2
/* the bytes of gdfs_work for max_open handles, and of a directory record of
 * max_dirent entries. GDFS_WORK_SIZE allows 80 bytes a handle where a handle
 * takes 84, so it falls short past 8 handles */
#define GDFS_WORK_SIZE(max_open) (4340 + ((max_open) * 80))
#define GDFS_DIRREC_SIZE(max_dirent) (20 + ((max_dirent) * 44))

/* gdFsInitOvl opens the library, and gdFsFinish closes it. these calls reach
 * the library through its interface: gdFsReinit, gdFsLoadDir, gdFsSetDir,
 * gdFsGetDirInfo, gdFsOpen, gdFsOpenRange, gdFsGetWorkHn, gdFsGetSysHn,
 * gdFsGetToc, gdFsGetDrvStat, gdFsReqDrvStat, gdFsIsTrayOpen,
 * gdFsEntryErrFuncAll, gdFsExecServer, the gdFsDa calls, and gdFsReadW and
 * the five after it at this header's end. while the library is closed, each
 * returns 0, null or FALSE, or does nothing. gdFsReinit returns GDD_ERR_INIT
 * instead. while the library is open, each but gdFsReinit needs the work area
 * gdFsInitOvl takes, and so does gdFsFinish. gdFsInitOvl opens the library
 * even where it refuses gdfs_work */

/* the library's own requests run through the system handle, which gdFsGetSysHn
 * returns. a call that makes one returns GDD_ERR_BUSY while the system handle's
 * request runs. it returns the same when the drive refuses the request. a call
 * that waits for its request returns GDD_ERR_OK once it completes. it returns
 * GDD_ERR_TOUT after 20 seconds without progress. it returns the request's
 * GDD_ERR_ code where the request fails */

/* the same as gdFsInitOvl */
Sint32 gdFsInit(Sint32 max_open, void *gdfs_work, Sint32 max_dirent,
                void *dirbuf);
/* open the library, and start it in gdfs_work with max_open file handles.
 * dirbuf holds the current directory, of max_dirent entries. it starts the
 * drive and loads the root directory. low memory can name an app root, a
 * directory of the disc that stands in for the root. the call then loads
 * that directory in the root's place. a library already started returns
 * GDD_ERR_OK at once. gdfs_work must be 32-byte aligned: it returns
 * GDD_ERR_32ALIGN, with gdfs_work untouched, where it isn't. a drive that
 * fails to start returns GDD_ERR_RESET, GDD_ERR_TRAYOPEND or the wait's
 * error. GDD_ERR_DISC means a disc that isn't a GD-ROM, or a
 * volume without an ISO 9660 descriptor. it also means an empty root.
 * GDD_ERR_MOUNT means a volume or a root it can't read. GDD_ERR_DIROVER means a
 * root of more than max_dirent entries */
Sint32 gdFsInitOvl(Sint32 max_open, void *gdfs_work, Sint32 max_dirent,
                   void *dirbuf);
/* close every handle, and start the library again in the work area gdFsInitOvl
 * took. start the drive as gdFsInitOvl does. the global error callback stays.
 * the call forgets the tray state gdFsIsTrayOpen reports. it returns
 * GDD_ERR_INIT before gdFsInitOvl and after gdFsFinish, and otherwise the
 * drive's start's result */
Sint32 gdFsReinit(void);
/* remove the library's interrupt handlers, close every handle, and close the
 * library */
void gdFsFinish(void);
GDFS_DIRREC gdFsCreateDirhn(void *dirbuf, Sint32 max_dirent);
/* load the directory dirname into gf_dirrec, or into the current directory for
 * a null gf_dirrec. a dirname that starts with a slash or a backslash is a path
 * from the root. where low memory names an app root, the path starts there.
 * any other dirname is a name in the current directory. names match whatever
 * their case. it returns GDD_ERR_OK. where gf_dirrec holds the directory
 * already, it doesn't read it again. it returns GDD_ERR_NOTFOUND for no such
 * directory, or a path table it can't read. it returns GDD_ERR_NOTDIR for a
 * file. a read that fails, and GDD_ERR_DIROVER for more entries than
 * gf_dirrec holds, leave gf_dirrec marked unread */
Sint32 gdFsLoadDir(const char *dirname, GDFS_DIRREC gf_dirrec);
/* copy gf_dirrec into the current directory, as many of its entries as fit. it
 * returns GDD_ERR_DIROVER when some don't fit, and GDD_ERR_OK otherwise */
Sint32 gdFsSetDir(GDFS_DIRREC gf_dirrec);
Sint32 gdFsChangeDir(const char *dirname);
/* open fname from gf_dirrec, or from the current directory when gf_dirrec is
 * null, on the first closed file handle. fname matches whatever its case. it
 * returns the handle, and sets the global error to GDD_ERR_OK. it returns null
 * with the global error GDD_ERR_NOTFOUND when no entry has that name, and with
 * GDD_ERR_NOHNDL when every file handle is open */
GDFS gdFsOpen(const char *fname, GDFS_DIRREC gf_dirrec);
/* open nsct sectors from frame address stsct as a file, as gdFsOpen opens an
 * entry, with gdFsOpen's results. 45150 is the high-density area's first frame
 * address. a stsct below it returns null, with the global error
 * GDD_ERR_ILLREQ */
GDFS gdFsOpenRange(Sint32 stsct, Sint32 nsct);
typedef struct GDS_FS_DIRINFO {
    Sint32 fad; /* the entry's first frame address */
    Sint32 fsize; /* its size in bytes */
    Uint8 flag; /* its GDD_FF_ bits */
    Uint8 pad[3];
} GDFS_DIRINFO;
/* copy the frame address, size and flags of name's entry in the current
 * directory into dirinfo. name matches whatever its case. it returns
 * GDD_ERR_OK, or GDD_ERR_NOTFOUND */
Sint32 gdFsGetDirInfo(const char *name, GDFS_DIRINFO *dirinfo);
Bool gdFsGetFileSize(GDFS gdfs, Sint32 *fsize);
Bool gdFsGetFileSctSize(GDFS gdfs, Sint32 *fsctsize);
Bool gdFsGetFileFad(GDFS gdfs, Sint32 *fad);
/* gdFsSeek origins: the file's start, its next sector to read, or its end */
#define GDD_SEEK_SET 0
#define GDD_SEEK_CUR 1
#define GDD_SEEK_END 2
Sint32 gdFsSeek(GDFS gdfs, Sint32 sctno, Sint32 type);
Sint32 gdFsTell(GDFS gdfs);
Sint32 gdFsCheckEof(GDFS gdfs, Bool *iseof);
/* read up to nsct sectors from the handle's next sector into buf, and wait for
 * them. the read stops at the file's end. a 32-byte-aligned buf takes the
 * handle's transfer mode, and any other the CPU. while another request runs or
 * the drive refuses the read, it tries again. after 20000 tries it returns
 * GDD_ERR_TOUT. a request's error returns at once. otherwise it returns the
 * wait's result */
Sint32 gdFsRead(GDFS gdfs, Sint32 nsct, void *buf);
Sint32 gdFsReqRd32(GDFS gdfs, Sint32 nsct, void *buf);
Sint32 gdFsGetStat(GDFS gdfs);
Sint32 gdFsGetErrStat(GDFS gdfs);
/* abort the handle's read, or its busy request, and wait for it to end. a
 * handle that is neither reading nor busy goes idle, and gdFsStopRd returns
 * GDD_ERR_OK. while another handle's request runs, it returns GDD_ERR_BUSY.
 * before it aborts, it waits for the drive's wait value to reach 1. it returns
 * GDD_ERR_TOUT where that takes over 20 seconds. otherwise it returns the
 * wait's result */
Sint32 gdFsStopRd(GDFS gdfs);
Sint32 gdFsGetNumRd(GDFS gdfs);
/* seek the head to the handle's next sector, and wait for the seek. it returns
 * GDD_ERR_BUSY when a request is running or the drive refuses the seek, and
 * otherwise the wait's result */
Sint32 gdFsMovePickup(GDFS gdfs);
/* start a read of nsct sectors from the handle's next sector, up to the file's
 * end. the drive holds the sectors it reads until gdFsTrans32 moves them. it
 * returns the sectors requested, or GDD_ERR_ILLHNDL for a closed handle. it
 * returns 0 while another request runs. it also returns 0 when nothing is left
 * to read, or the drive refuses the read. either marks the handle's request
 * complete */
Sint32 gdFsReqGdRd(GDFS gdfs, Sint32 nsct);
/* start moving nbytes of the sectors the drive holds for the gdFsReqGdRd read
 * into buf, by DMA. buf must be aligned to 32 bytes, or it returns
 * GDD_ERR_32ALIGN. nbytes must be a multiple of 32, or it returns
 * GDD_ERR_SIZE. it returns GDD_ERR_NOTREAD when the handle's request isn't a
 * gdFsReqGdRd read. it returns GDD_ERR_OK once the transfer starts. when the
 * drive refuses it, it returns GDD_ERR_SIZEOVER for the drive's -1, and
 * GDD_ERR_BUSY otherwise */
Sint32 gdFsTrans32(GDFS gdfs, Sint32 nbytes, void *buf);
Sint32 gdFsGetTransStat(GDFS gdfs);
GDFS gdFsGetWorkHn(void);
GDFS gdFsGetSysHn(void);
/* read the disc's table of contents of type into buf through the system
 * handle, and wait for it */
Sint32 gdFsGetToc(Sint32 type, void *buf);
void gdFsClose(GDFS gdfs);
/* the drive state, or GDD_DRVSTAT_CANTREAD while the drive is busy */
Sint32 gdFsGetDrvStat(void);
/* request a frame's Q channel subcode through the system handle, and return
 * GDD_ERR_OK without waiting. the request's data is never read */
Sint32 gdFsReqDrvStat(void);
/* TRUE once the library has found the tray open, and FALSE otherwise. it finds
 * the tray open where this call's gdFsGetDrvStat returns GDD_DRVSTAT_OPEN, and
 * where a request fails with GDD_ERR_TRAYOPEND or GDD_ERR_UNITATTENT. a
 * gdFsInitOvl that starts the drive forgets it, and so does gdFsReinit. where
 * gdFsGetDrvStat returns GDD_DRVSTAT_BUSY, this call also calls
 * gdFsReqDrvStat */
Bool gdFsIsTrayOpen(void);
void gdFsEntryRdEndFunc(GDFS gdfs, GDFS_FUNC func, void *obj);
void gdFsEntryTrEndFunc(GDFS gdfs, GDFS_FUNC func, void *obj);
void gdFsEntryErrFunc(GDFS gdfs, GDFS_ERRFUNC erfunc, void *obj);
void gdFsEntryErrFuncAll(GDFS_ERRFUNC erfunc, void *obj);
void gdFsExecServer(void);
/* CD-DA requests use the system handle and return GDD_ERR_OK as soon as the
 * drive accepts them. with a drive of version 1.01 or later, the library keeps
 * the play gdFsDaPlay or gdFsDaPlaySct starts. gdFsDaRelease uses it */

/* play tracks st_track to end_track, repeated reptime times. under an app
 * root, track 4 stands for the track low memory names with the root. every
 * other track moves by as much. it returns GDD_ERR_BUSY for a st_track below
 * 3 */
Sint32 gdFsDaPlay(Sint32 st_track, Sint32 end_track, Sint32 reptime);
/* play frame addresses st_sct to end_sct, as gdFsDaPlay plays tracks. it
 * returns GDD_ERR_BUSY for a st_sct below 45150 */
Sint32 gdFsDaPlaySct(Sint32 st_sct, Sint32 end_sct, Sint32 reptime);
/* gdFsDaStop and gdFsDaPause each pause the play */
Sint32 gdFsDaStop(void);
Sint32 gdFsDaPause(void);
/* resume the play. a kept play that was paused where it started plays again
 * from its start. it takes its own repeat count, and stays kept. otherwise the
 * play resumes with reptime, and the library forgets the play it kept */
Sint32 gdFsDaRelease(Sint32 reptime);
/* the head position; min, sec and frame are the time within the track */
typedef struct GDS_FS_DAINFO {
    Sint32 track;
    Sint32 min;
    Sint32 sec;
    Sint32 frame;
    Sint32 fad;
} GDFS_DAINFO;
/* request a frame's whole subcode. once the request completes, the server
 * decodes the head position into dainfo, which must stay valid until then. a
 * subcode with no valid position fails the request with GDD_ERR_READ */
Sint32 gdFsDaGetInfo(GDFS_DAINFO *dainfo);

/* the boot ROM's GD-ROM drive calls, which gdc_lib.src enters */

/* issue command cmd with the parameters at param. it returns the request's
 * number, or 0 when the drive refuses the command */
Sint32 gdGdcReqCmd(Sint32 cmd, void *param);
/* the state of request gdchn, with the drive's report of it in stat */
Sint32 gdGdcGetCmdStat(Sint32 gdchn, void *stat);
/* run a step of the drive's server */
void gdGdcExecServer(void);
/* initialize the drive's calls */
void gdGdcInitSystem(void);
/* store the drive state and the disc type in info. it returns 1 while the
 * drive is busy */
Sint32 gdGdcGetDrvStat(Sint32 *info);
/* end a DMA from the drive, on its end interrupt. func, with obj, is the
 * transfer's end callback, or null */
void gdGdcG1DmaEnd(GDFS_FUNC func, void *obj);
/* start a DMA of what request gdchn has read: param holds the address and the
 * byte count. it returns 0 when the DMA starts */
Sint32 gdGdcReqDmaTrans(Sint32 gdchn, Sint32 *param);
/* the state of request gdchn's DMA, with a byte count in size */
Sint32 gdGdcCheckDmaTrans(Sint32 gdchn, Sint32 *size);
/* abort request gdchn */
void gdGdcReadAbort(Sint32 gdchn);
/* reset the drive's calls */
void gdGdcReset(void);

typedef struct {
    void *(*malloc)(Uint32 size);
    void (*free)(void *ptr);
    void *(*calloc)(Uint32 count, Uint32 size);
    void *(*realloc)(void *ptr, Uint32 size);
} SYS_MALLOC_IF;

/* make malloc_if the interface every heap call goes through. a null malloc_if
 * makes it the heap's own. it returns the interface before */
SYS_MALLOC_IF *syMallocChangeIF(SYS_MALLOC_IF *malloc_if);
void *syCalloc(Uint32 count, Uint32 size);
/* realloc under the library's own name. in the GCC port, the heap's own
 * realloc takes a null ptr as a malloc. when no block can take size bytes, it
 * returns null and leaves ptr as it was */
/* @bug in the original, the heap's own realloc frees ptr before it looks for
 * room. so a request it can't meet returns null with ptr freed. a null ptr
 * isn't taken as a malloc: its header is read at 0xffffffe0. a move to a
 * higher address copies the wrong units, and can write past the new block. a
 * move to a lower address writes a unit past the new block when the block
 * doesn't grow */
void *syRealloc(void *ptr, Uint32 size);

#define KBD_CFGINI 0x00
typedef Uint32 SY_CACHE_FORM;
typedef Uint32 SY_INT_MODE;
#define SYD_CACHE_FORM_IC_ENABLE 0x00000100
#define SYD_CACHE_FORM_OC_ENABLE 0x00000001
#define SYD_CACHE_FORM_P1_CB 0x00000004
#define syCacheInit(form)                                                      \
    ((void (*)(SY_CACHE_FORM))(0xa0000000 | (Uint32)syCacheInit_P2_))(form)

void pdInitPeripheralEx(Sint32 logic, Sint32 *permap, void **recvbuf,
                        void *sendbuf, Sint32 num);
void pdExecPeripheralServerUser(void);
void pdSetOptimize(Uint32 count);
Uint32 pdGetOptimize(void);
void pdSetThreshold(Uint8 on, Uint8 off);
void pdGunEnter(Uint32 portbit);
void pdGunLeave(void);
Sint32 pdGunCheck(void);
void pdGunGetPosition(Sint32 *x, Sint32 *y);
Sint32 pdGunGetLatchedPort(void);
void pdGunSetFlashColor(Uint32 color);
Uint32 pdGunGetFlashColor(void);
void pdGunSetTrigger(Uint32 port);
void pdGunSetCallback(Sint32 (*func)(void));

void sySqInit(void);
void sySqFinish(void);
Sint32 syExtChkInit(void);
Sint32 syExtChkExit(void);

typedef struct GDS_FS_LIF GDFS_LIF;
/* the sectors x bytes take, rounded up */
#define gdFsCalcSctSize(x) (((x) + 2047) >> 11)
#define GDFS_TOC_HD_AREA 1
#define GDFS_TOC_SIZE 408
/* read nsct sectors from frame address fad into buf through the system
 * handle, and wait for them. it returns GDD_ERR_BUSY while the system handle's
 * request is running, and otherwise gdFsRead's result */
Sint32 gdFsReadW(Sint32 fad, Sint32 nsct, void *buf);
Sint32 gdFsSetGlobalErr(Sint32 err);
Sint32 gdFsGetGlobalErr(void);
Sint32 gdFsLoadDirFast(const char *dirname, GDFS_DIRREC gf_dirrec);
GDFS gdFsOpenFast(const char *fname, GDFS_DIRREC gf_dirrec);
/* open the closed handle gdfs on fsize bytes from frame address fad, as entry
 * fid, with no callbacks and the default transfer mode. gdfs must not be null.
 * it returns gdfs, or null when gdfs is open */
GDFS gdFsCreateHn(GDFS gdfs, Sint32 fid, Sint32 fad, Sint32 fsize);
extern const char *const sygTmrBuild;

#endif
