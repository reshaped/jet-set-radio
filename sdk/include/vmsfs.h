/* the backup library's VMS file system */
#ifndef VMSFS_H
#define VMSFS_H
#include <sg_xpt.h>
#include <shinobi.h>

/* drives: the two expansion sockets of each of the four controller ports */
#define VMSFS_DRIVES 8
/* the most bytes of a file name, and the bytes of a volume label */
#define FNAME_SIZE 12
#define VOLUME_SIZE 32

/* a card's layout. vmsio_get_media_info fills it from the card's media and
 * device information, all but user_blocks. it gives every card an exec_size
 * of 128 blocks, and a last_byte of 511. each _size is in blocks */
struct vmsfs_media {
    Sint32 last_block; /* the highest block number on the card */
    Sint32 partition;
    Sint32 system_block;
    Sint32 fat_block;
    Sint32 fat_size;
    /* @bug where a failed write replaces the directory's first block, only
     * the system block takes the new one. dir_block keeps the failed block,
     * and the directory's later reads and writes still start from it */
    Sint32 dir_block;
    Sint32 dir_size;
    Sint32 spare_block;
    Sint32 spare_size;
    Sint32 icon;
    Sint32 unk_28;
    Sint32 last_byte; /* the highest byte offset in a block */
    Sint32 user_blocks;
    Sint32 exec_block;
    Sint32 exec_size;
    /* a block read takes read_phases commands of read_bytes each, and a
     * block write write_phases commands of write_bytes each */
    Sint32 read_phases;
    Sint32 write_phases;
    Sint32 read_bytes;
    Sint32 write_bytes;
};

/* a card's capacity, as vmsfs_context.capacity and vmsfs_drive.capacity hold
 * it, and as an index into buCapsFats, buCapsDirs and buProgMaxTbl */
enum { CARD_128KB, CARD_256KB, CARD_512KB, CARD_1MB, CARD_SIZES };

struct vmsfs_context {
    /* the type vmsfs_setdevicetype took, 0 or 1. get_word and set_word
     * read and write the cards' words in its byte order */
    Sint32 device_type;
    /* buInit's capacity as a CARD_ index, not as its BUD_CAPACITY_ code.
     * nothing reads it */
    Sint32 capacity;
    /* whether each drive gets its work area from vmsfs_setwork, not buInit */
    Sint32 dynamic_work;
    Uint16 (*get_word)(void *buf, Sint32 offset);
    void (*set_word)(void *buf, Sint32 offset, Uint16 value);
};
/* vmsfs_init points _vm at buVmsContext. SHC lays out bss by first
 * declaration, so vmsphys.c's bss holds these in the order declared here */
extern struct vmsfs_context buVmsContext;
extern struct vmsfs_context *_vm;

struct vmsfs_drive {
    Sint16 number;
    char has_work;
    Sint32 capacity; /* the card's CARD_ index */
    char mounted;
    char ready;
    char sys_cached;
    char fat_cached;
    char dir_cached;
    Sint16 sys_blocks;
    Sint16 fat_blocks;
    Sint16 dir_blocks;
    Sint16 gap;
    Sint32 find_slot;
    struct vmsfs_media *media;
    Uint8 *sys;
    Uint8 *fat;
    Uint8 *dir;
    Uint8 *work; /* the card's system block, FAT and directory, after a gap */
    Sint32 progress; /* the running command's progress, out of progress_max */
    Sint32 progress_max;
    char fat_unsaved[16]; /* nothing reads it */
    /* a flag for each cached directory block the card has yet to get */
    char dir_unsaved[256];
};
extern struct vmsfs_drive buVmsDrive[];

typedef struct {
    char open;
    Uint8 copyflag;
    Uint16 hdrofs;
    Sint32 mode;
    Sint32 type;
    Sint32 index;
    char fname[16];
    Uint8 time[8];
    Sint32 drive;
    Sint32 slot;
    Sint32 written;
    Sint32 remaining;
    Sint32 first_block;
    Sint32 prev_block;
    Sint32 next_block;
    Sint32 unk_44;
} BUS_FILE;
typedef BUS_FILE *BUFILE;

/* file system calls that return at once */
/* start the file system. drives is a mask, bit n for drive n, and capacity a
 * BUD_CAPACITY_ code. work, if not null, must hold BUM_WORK_SIZE bytes for that
 * capacity and the mask's count of drives. the drives share it. with work null,
 * a drive has no work area until vmsfs_setwork gives it one. work with a
 * capacity that is no BUD_CAPACITY_ code leaves every drive without a work
 * area. vmsfs_setwork then refuses to give one. it returns BUD_ERR_OK */
Sint32 vmsfs_init(Sint32 capacity, Sint32 drives, void *work);
Sint32 vmsfs_exit(void);
Uint32 vmsfs_isready(void);
Sint32 vmsfs_ismount(Sint32 drive);
Sint32 vmsfs_unmount(Sint32 drive);
Sint32 vmsfs_isformat(Sint32 drive);
Sint32 vmsfs_getinfo(Sint32 drive, BUS_DISKINFO *info);
/* the free blocks a file of type can take. for the executable file, they run
 * from block 0 up to the first block that isn't free. they are exec_size at
 * most. for any other file, they are every free user block. a drive without a
 * work area or a mounted card returns BUD_ERR_NO_DISK, and an unformatted card
 * BUD_ERR_UNFORMAT */
Sint32 vmsfs_diskfree(Sint32 drive, Sint32 type);
/* vmsfs_findfirst copies the first file's name into fname: its 12 bytes, then a
 * NUL. vmsfs_findnext copies the next file's. vmsfs_findfirst_ex and
 * vmsfs_findnext_ex fill finfo too. fname must hold 13 bytes. the walk covers
 * one directory slot for each user block. each call returns BUD_ERR_OK, or
 * BUD_ERR_FILE_NOT_FOUND once no file is left */
Sint32 vmsfs_findfirst(Sint32 drive, char *fname);
Sint32 vmsfs_findnext(Sint32 drive, char *fname);
Sint32 vmsfs_findfirst_ex(Sint32 drive, char *fname, BUS_FILEINFO *finfo);
Sint32 vmsfs_findnext_ex(Sint32 drive, char *fname, BUS_FILEINFO *finfo);
Sint32 vmsfs_xfind(Sint32 drive, char *fname);
/* open fname for reading in *file, and return BUD_ERR_OK. any failure leaves
 * *file null. a file's chain must link as many user blocks as its entry counts,
 * and then end. any other returns BUD_ERR_FILE_BROKEN. so does a file closed
 * with no block written, whose entry names no first block. 8 open files
 * return BUD_ERR_CANNOT_OPEN. a drive without a work area or a mounted card
 * returns BUD_ERR_NO_DISK, and an unformatted card BUD_ERR_UNFORMAT */
/* @bug a name no file has returns BUD_ERR_FILE_BROKEN too, never
 * BUD_ERR_FILE_NOT_FOUND */
Sint32 vmsfs_fopen(Sint32 drive, const char *fname, BUFILE *file);
/* both create calls take a NUL-terminated name of at most 12 bytes. a new
 * file's directory slot stays free until vmsfs_fclose writes its entry. so
 * close the file before creating another on the same drive. any failure leaves
 * *file null.
 *
 * vmsfs_fcreate opens *file for writing and returns BUD_ERR_OK. it first
 * deletes any file of that name from the caches. the card loses that file when
 * the directory and FAT are next written. a directory whose first user_blocks
 * slots are all used returns BUD_ERR_CANNOT_CREATE, and 8 open files
 * BUD_ERR_CANNOT_OPEN. either leaves the old file deleted from the caches. a
 * drive without a work area or a mounted card returns BUD_ERR_NO_DISK, and an
 * unformatted card BUD_ERR_UNFORMAT */
Sint32 vmsfs_fcreate(Sint32 drive, const char *fname, BUS_TIME *time,
                     BUFILE *file);
/* create the executable file and open it for writing in *file, and return
 * BUD_ERR_OK. a card holds at most one. its blocks run in order from block 0,
 * which must be free. a card without an executable area returns
 * BUD_ERR_CANNOT_CREATE. so does a block 0 that isn't free, or a directory
 * whose first user_blocks slots are all used. a name that a file has returns
 * BUD_ERR_FILE_EXIST, and a card that holds an executable file
 * BUD_ERR_EXECFILE_EXIST. 8 open files return BUD_ERR_CANNOT_OPEN. a drive
 * without a work area or a mounted card returns BUD_ERR_NO_DISK, and an
 * unformatted card BUD_ERR_UNFORMAT */
Sint32 vmsfs_xcreate(Sint32 drive, const char *fname, BUS_TIME *time,
                     BUFILE *file);
Sint32 vmsfs_fsetparam(BUFILE file, Uint16 hdrofs, Uint8 copyflag);
Sint32 vmsfs_fisexist(Sint32 drive, const char *fname);
Sint32 vmsfs_fgetinfo(Sint32 drive, const char *fname, BUS_FILEINFO *finfo);
Sint32 vmsfs_fgetsize(Sint32 drive, const char *fname);
/* give drive the size bytes at addr as its work area, for the card capacity
 * vmsfs_connect found. the capacity is CARD_128KB before vmsfs_connect and
 * after an unmount. size must cover BUD_WORK_GAP bytes and 512 for each block
 * the drive caches. those are the system block, and the FAT and directory
 * blocks buCapsFats and buCapsDirs count. the drive is then mounted, with
 * nothing cached for vmsfs_mount to load. it returns BUD_ERR_OK. it returns
 * BUD_ERR_INVALID_PARAM where buInit gave the work areas, addr is null or size
 * is too small */
Sint32 vmsfs_setwork(Sint32 drive, void *addr, Sint32 size);
extern void (*_vmsfs_dbg_out)(const char *str);
/* format a message and print it through _vmsfs_dbg_out, if set. the message,
 * NUL included, must fit 512 bytes, even while _vmsfs_dbg_out is null */
void vmsfs_dpf(const char *format, ...);

/* file system calls that read or write the card, which run on a drive's fiber
 * as its command */
Sint32 vmsfs_mount(Sint32 drive);
/* format the card. it writes a zeroed system block, then the directory and the
 * FAT. the system block with the format mark comes last. with erase set, it
 * writes zeros to each block below the system block before the directory. a
 * block whose write fails with BUD_ERR_WRITE_ERROR is marked bad, and every
 * other block starts free.
 *
 * the cache reload that ends the format gives the result. what the directory,
 * FAT and last system block writes returned is lost. the first system block
 * write that fails returns BUD_ERR_ILLEGAL_DISK for BUD_ERR_WRITE_ERROR, and
 * BUD_ERR_NO_DISK for any other error. a layout the file system doesn't take
 * returns BUD_ERR_UNKNOWN_DISK. it returns BUD_ERR_NO_DISK for a drive without
 * a work area or a mounted card. it returns BUD_ERR_NO_DISK too where the media
 * information fails or an erase finds no card. the card then keeps the zeroed
 * system block */
Sint32 vmsfs_format(Sint32 drive, const Uint8 *volume, Sint32 icon,
                    const BUS_TIME *time, Sint32 erase);
/* close file, and free it whatever the result. a file open for writing gets its
 * directory entry. the directory's changed blocks, then the FAT, go to the
 * card. with report, such a close first starts the drive's progress over for
 * BUD_OP_CLOSEFILE. it returns the directory write's result. a failed one
 * writes no FAT, and a failed FAT write is ignored. a null file returns
 * BUD_ERR_INVALID_PARAM. on a drive without a work area, or without a mounted
 * and formatted card, nothing is written, and it returns BUD_ERR_OK */
Sint32 vmsfs_fclose(BUFILE file, Sint32 report);
Sint32 vmsfs_fread(BUFILE file, void *buf, Sint32 nblock);
Sint32 vmsfs_fwrite(BUFILE file, const void *buf, Sint32 nblock);
Sint32 vmsfs_fdelete(Sint32 drive, const char *fname);
Sint32 vmsfs_fdelete_ex(Sint32 drive, const char **fnames, Sint32 nfiles);
Sint32 vmsfs_fsetattr(Sint32 drive, const char *fname, Uint16 hdrofs,
                      Uint8 copyflag);
/* rename from to to. the directory takes all 12 bytes at to. a shorter name
 * must be padded with zeros, as vmsfs_c_setfname pads it */
Sint32 vmsfs_frename(Sint32 drive, const char *from, const char *to);
/* move the files' blocks up, to free the low blocks for an executable file.
 * each move takes the lowest used user block to the highest free one above it.
 * the moves end when no free block lies above the lowest used one. buf must
 * hold 512 bytes of scratch. each move copies its block on the card, and
 * changes the FAT and directory only in the caches. after the last move, it
 * writes the directory, and then the FAT if that succeeds. it returns the
 * error of the first write that fails, or BUD_ERR_OK. a failed block read or
 * write returns its error at once. the card's directory and FAT are then as
 * they were. a card that takes no executable file, or holds one, returns
 * BUD_ERR_ACCESS_DENIED. so does a FAT link that leaves its area. a drive
 * without a work area or a mounted card returns BUD_ERR_NO_DISK, and an
 * unformatted card BUD_ERR_UNFORMAT. the call sets neither the drive's
 * progress nor its progress_max. its reads and writes go on from the counts the
 * drive's last command left */
Sint32 vmsfs_xdefrag(Sint32 drive, void *buf);
Sint32 vmsfs_read_disk_image(Sint32 drive, void *buf);
Sint32 vmsfs_write_disk_image(Sint32 drive, const void *buf);
Sint32 vmsfs_load_file(Sint32 drive, const char *fname, void *buf,
                       Uint32 nblock);
/* read fname's blocks from block start, nblock of them, into buf. an nblock
 * of 0 reads to the file's end. start + nblock must not pass the file's end.
 * where it does, the port returns BUD_ERR_INVALID_PARAM */
/* @bug past the file's end, the original reads nothing more and still
 * returns BUD_ERR_OK */
Sint32 vmsfs_load_file_ex(Sint32 drive, const char *fname, void *buf,
                          Uint32 start, Uint32 nblock);
/* save the nblock blocks at buf as fname, in place of any file of that name.
 * where the free user blocks and the old file's are fewer than nblock, it
 * returns BUD_ERR_DISK_FULL. it writes nothing then. with BUD_FLAG_VERIFY in
 * flag it is vmsfs_save_file_verify. it returns the first error of the
 * create and the block writes, or BUD_ERR_OK. the close's result is lost. the
 * close writes the directory even after a failed write. so a failed save leaves
 * fname with the blocks written so far */
Sint32 vmsfs_save_file(Sint32 drive, const char *fname, const void *buf,
                       Uint32 nblock, BUS_TIME *time, Sint32 flag);
Sint32 vmsfs_save_exec_file(Sint32 drive, const char *fname, const void *buf,
                            Uint32 nblock, BUS_TIME *time, Sint32 flag);
/* recognize the card in drive, and read its block 0, without mounting it. it
 * returns the card's BUD_CAPACITY_ code, and keeps the capacity for
 * vmsfs_setwork. it returns BUD_ERR_UNKNOWN_DISK for a layout the file system
 * doesn't take, and BUD_ERR_NO_DISK when the card doesn't answer */
Sint32 vmsfs_connect(Sint32 drive);
/* write the nblock blocks at buf over fname, the executable file, from its
 * block start. it writes the card's blocks of the same numbers, where
 * vmsfs_xwrite1 put the file's. it returns BUD_ERR_ACCESS_DENIED for a file
 * that isn't the executable. it returns BUD_ERR_INVALID_PARAM for blocks past
 * the file's end. a chain that leaves the user blocks, or doesn't end at the
 * file's length, returns BUD_ERR_FILE_BROKEN */
Sint32 vmsfs_rewrite_exec_file(Sint32 drive, const char *fname, const void *buf,
                               Uint32 start, Uint32 nblock);

/* read and write the cards' words big-endian for a type with bit 0 set, and
 * little-endian for one with bit 0 clear */
void vmsfs_setdevicetype(Sint32 type);
/* keep only the capacity, for drives that get their work from vmsfs_setwork */
Sint32 vmsfs_init_work_new(Sint32 capacity, Sint32 drives, Uint8 *work);
/* divide buInit's work area among the drives */
Sint32 vmsfs_init_work_normal(Sint32 capacity, Sint32 drives, Uint8 *work);
/* zero a drive's record, but for its media pointer */
Sint32 vmsfs_resetwork(Sint32 drive);
/* vmsfs_mount for a drive whose work area came from vmsfs_setwork. it loads the
 * caches without reading the card's media information */
Sint32 vmsfs_mount2(Sint32 drive);
/* count free blocks across all FAT entries, including those outside the user
 * area */
Sint32 vmsfs_sysdiskfree(Sint32 drive);
/* write buf to the file's next block, and add the block to its chain. the block
 * is the highest free user block that no directory entry starts at. each higher
 * free block an entry starts at is marked as a chain's end on the way. a first
 * write that fails with BUD_ERR_NO_DISK returns it. any other failure marks the
 * block bad. the next try takes the highest free user block left, whether or
 * not an entry starts at it. every later failure does the same, until a write
 * succeeds. it returns BUD_ERR_DISK_FULL when no free user block is left */
/* @bug the retries don't stop at BUD_ERR_NO_DISK. with the card gone, the
 * call marks every free user block bad in the cache, and returns
 * BUD_ERR_DISK_FULL */
Sint32 vmsfs_fwrite1(BUFILE file, const void *buf);
/* write the executable file's next block, the one whose number is the count
 * already written. it returns BUD_ERR_DISK_FULL when that block isn't free,
 * or isn't below exec_size. a failed write returns its error, with no other
 * block tried */
Sint32 vmsfs_xwrite1(BUFILE file, const void *buf);
/* read a file's next block, and return the blocks it has left. at the file's
 * end it reads nothing and returns 0. it returns BUD_ERR_GENERIC when the
 * chain ends before the file's length. it returns BUD_ERR_FILE_BROKEN when the
 * chain reaches a free or bad FAT word */
Sint32 vmsfs_fread1(BUFILE file, void *buf);
Sint32 vmsfs_fsettime(Sint32 drive, const char *fname, const BUS_TIME *time);
Sint32 vmsfs_fgettime(Sint32 drive, const char *fname, BUS_TIME *time);
Sint32 vmsfs_getvolume(Sint32 drive, Uint8 *volume);
Sint32 vmsfs_setvolume(Sint32 drive, const Uint8 *volume);
Sint32 vmsfs_stat(void); /* does nothing, and returns 0 */
/* save as vmsfs_save_file and vmsfs_save_exec_file do, but for their check
 * of the room, then read each block back. a block that differs returns
 * BUD_ERR_VERIFY, and the file stays on the card as written */
Sint32 vmsfs_save_file_verify(Sint32 drive, const char *fname, const void *buf,
                              Uint32 nblock, BUS_TIME *time, Sint32 flag);
Sint32 vmsfs_save_exec_file_verify(Sint32 drive, const char *fname,
                                   const void *buf, Uint32 nblock,
                                   BUS_TIME *time, Sint32 flag);
/* point file at its block'th block from its first, whatever origin says, and
 * return the blocks left. each step counts file->remaining down. the seek
 * returns 0 at a step that finds the chain and remaining ended together. it
 * returns BUD_ERR_GENERIC at one that finds either ended alone */
/* @bug the seek doesn't reset file->remaining first. so a seek after a read
 * or another seek counts down from too few */
Sint32 vmsfs_fseek(BUFILE file, Uint32 block, Sint32 origin);
/* store fname's chain at chain: its blocks in order, then the last block's FAT
 * word. that is one more word than the file has blocks. it returns the file's
 * directory slot, or BUD_ERR_FILE_NOT_FOUND for no such file. a chain that
 * leaves the user blocks or doesn't end at the file's length returns
 * BUD_ERR_FILE_BROKEN. the port stops at the first block outside the user
 * blocks */
/* @bug the original stores a broken chain whole first. it can read FAT words
 * past the FAT to do it */
Sint32 vmsfs_scanfile(Sint32 drive, const char *fname, Uint16 *chain);

/* a drive's command, which the drive's fiber runs */
struct vmsfs_command {
    Sint32 unk_00;
    /* TRUE from vmsfs_c_setparam until the drive's fiber ends the command.
     * buStat reports it */
    Sint32 busy;
    Sint32 op;
    Sint32 unk_0c;
    Sint32 drive;
    Sint32 param1;
    Sint32 param2;
    Sint32 param3;
    Sint32 param4;
    Sint32 param5;
    Sint32 param6;
    char fname[16];
    char second_name[16];
    Uint8 volume[VOLUME_SIZE];
    BUS_TIME time;
    BU_COMPLETECALLBACK complete;
    BU_PROGRESSCALLBACK progress;
    Uint32 param;
};
/* SHC lays out bss by first declaration, so vmscmd.c's bss holds these in
 * the order declared here */
extern Sint32 buLastError[VMSFS_DRIVES];
extern struct vmsfs_command buVmsCmd[VMSFS_DRIVES];

/* each drive holds one command. vmsfs_c_setfunc sets its operation, and
 * vmsfs_c_setparam its arguments, which makes the drive busy.
 * vmsfs_c_synch gives each drive's fiber a turn, which runs its command
 * until it sleeps or ends. at the command's end, the fiber clears it and
 * the drive's busy flag, then calls the completion callback */
Sint32 vmsfs_c_init(Sint32 drives);
Sint32 vmsfs_c_exit(void);
void vmsfs_c_synch(void);
Sint32 vmsfs_c_getstate(Sint32 drive);
void vmsfs_c_setfunc(Sint32 drive, Sint32 op);
void vmsfs_c_setparam(Sint32 drive, Sint32 param1, Sint32 param2, Sint32 param3,
                      Sint32 param4, Sint32 param5, Sint32 param6);
void vmsfs_c_setvolume(Sint32 drive, const Uint8 *volume);
void vmsfs_c_setfname(Sint32 drive, const char *fname, const char *second_name);
void vmsfs_c_settime(Sint32 drive, const BUS_TIME *time);
void vmsfs_c_progress(Sint32 drive, Sint32 op, Sint32 count, Sint32 max);
void vmsfs_c_execcallback(Sint32 drive, Sint32 op, Sint32 status);
void vmsfs_c_setcompletecallback(BU_COMPLETECALLBACK func);
void vmsfs_c_setprogresscallback(BU_PROGRESSCALLBACK func);
void vmsfs_c_setcallbackparam(Uint32 param);

/* a card call's result once kdIsChanged shows the drive's device connected
 * or removed */
#define VMSIO_CHANGED ((Sint32)0xffffff30)

/* card block access over the Maple bus, through Kaede. vmsio_get_media_info
 * recognizes the card in a drive. vmsio_block_read and vmsio_block_write
 * return BUD_ERR_NO_DISK unless the drive holds that card when they start.
 * these three calls send the card their commands, and send a command again
 * when the card answers KDD_RES_TRANSMITAGAIN. they sleep the calling fiber
 * until Kaede queues each command, and again until the card responds. where
 * the card changes during the call, each returns VMSIO_CHANGED. the other
 * calls here return at once */
void vmsio_init(void);
void vmsio_exit(void);
/* fill every field of media but user_blocks for the card in drive. recognize
 * the card for the block calls. it returns BUD_ERR_OK, or BUD_ERR_NO_DISK when
 * the drive holds no storage device or kdDevGetStorageInfo fails. it returns
 * BUD_ERR_NO_DISK too where the card answers anything but its media
 * information. a failure can leave media partly filled */
Sint32 vmsio_get_media_info(Sint32 drive, struct vmsfs_media *media);
/* read block of drive's card into the 512 bytes at buf. the read takes
 * read_phases commands of read_bytes each, as the drive's media gives them. it
 * returns BUD_ERR_OK, or BUD_ERR_GENERIC when the card answers a command with
 * KDD_RES_FILEERROR. for any other answer, it returns BUD_ERR_NO_DISK. a
 * failure can leave buf partly filled */
Sint32 vmsio_block_read(Sint32 drive, Sint32 block, void *buf);
/* write the 512 bytes at buf to block of drive's card. the write takes
 * write_phases commands of write_bytes each, as the drive's media gives them.
 * it then asks the card for the write's result. it returns BUD_ERR_OK, or
 * BUD_ERR_WRITE_ERROR when the card answers that request with
 * KDD_RES_FILEERROR. for any other answer, KDD_RES_FILEERROR to a write
 * command included, it returns BUD_ERR_NO_DISK */
Sint32 vmsio_block_write(Sint32 drive, Sint32 block, const void *buf);
Sint32 vmsio_isready(Sint32 drive);
Sint32 vmsio_ismount(Sint32 drive);
/* -1 if the two 512-byte blocks differ, else 0 */
Sint32 vmsfs_memcmp(const void *buf1, const void *buf2);

/* set how many times the retry calls below try a failed vmsio call again,
 * and return count. a count of -1 tries until the call succeeds. a card that
 * changes ends a retry call with BUD_ERR_NO_DISK at once. a retry call that
 * fails returns BUD_ERR_NO_DISK or BUD_ERR_GENERIC, or for a write
 * BUD_ERR_WRITE_ERROR. each reports one step of its drive's progress, and
 * each failed try adds one to progress_max */
Sint32 vmsfs_setretry(Sint32 count);
Sint32 vmsfs_mediainfo_retry(Sint32 drive, struct vmsfs_media *media);
Sint32 vmsfs_read_retry(Sint32 drive, Sint32 block, void *buf);
Sint32 vmsfs_write_retry(Sint32 drive, Sint32 block, const void *buf);

/* file system fibers: one for each drive, on one fiber server */
struct rf_server *vmsfb_init(void);
Sint32 vmsfb_create(void (*func)(void), void *stack, Sint32 size);
void vmsfb_exec(void);
void vmsfb_exit(void);
void vmsfb_sleep(void);
void vmsfb_end(void);

#endif
