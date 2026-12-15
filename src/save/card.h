#ifndef JGR_CARD_H
#define JGR_CARD_H

/* the backup library numbers eight drives, two to a controller port. the save
 * and load dialogs use drives 0 and 1, port A's. the system file takes
 * SYSTEM_BLOCKS blocks of a card, and the VMU program takes PROGRAM_BLOCKS */
enum { CARD_DRIVES = 8, SYSTEM_BLOCKS = 4, PROGRAM_BLOCKS = 30 };

/* the backup library's BUD_ERR_OK, BUD_ERR_BUSY, BUD_ERR_NO_DISK,
 * BUD_ERR_UNFORMAT and BUD_ERR_FILE_NOT_FOUND. each is spelled as the int its
 * calls return */
enum {
    VMU_OK = 0,
    VMU_BUSY = -1,
    VMU_NO_DISK = -255,
    VMU_UNFORMATTED = -253,
    VMU_FILE_NOT_FOUND = -251
};

/* buGetDiskFree's type for the blocks free to files other than the VMU
 * program, the SDK's BUD_FILETYPE_NORMAL */
enum { VMU_NORMAL_FILE = 0 };

/* the copy flag that marks a card file not to be copied, the SDK's
 * BUD_FLAG_COPYDISABLE */
enum { COPY_DISABLED = 255 };

/* CardTime, DiskInfo and FileInfo are the library's BUS_TIME, BUS_DISKINFO
 * and BUS_FILEINFO, field for field. the original passes them to the library
 * as they are */
typedef struct {
    unsigned short year;
    unsigned char month, day, hour, minute, second, weekday;
} CardTime;

typedef struct {
    char volume[32];
    unsigned short total_blocks, total_user_blocks, free_blocks,
        free_user_blocks;
    unsigned short total_exec_blocks, free_exec_blocks, block_size, icon;
    CardTime time;
} DiskInfo;

typedef struct {
    unsigned size;
    unsigned short blocks;
    unsigned char type, copy_flag;
    unsigned short header_offset;
    CardTime time;
} FileInfo;

/* a drive as the library's callbacks last reported it. a mount that succeeds
 * sets mounted, and sets ready too if disk could be read. a card's removal
 * clears both and zeroes disk, count and total. result is the status of the
 * last operation to complete, 0 for success. a failed mount and a removal
 * leave it as it was. operation, count and total follow a running operation,
 * and operation is 0 between operations */
typedef struct {
    unsigned short mounted, ready;
    int result, count, total, operation;
    DiskInfo disk;
} Card;

/* indexed by drive. the callbacks write it from the library's server, at
 * each Maple DMA end */
extern Card cards[CARD_DRIVES];
/* register the completion and progress callbacks. start_cards hands it to
 * buInit, which calls it on success */
void setup_card_callbacks(void);

#ifdef NONMATCHING
#include <sg_xpt.h>
/* the library functions that the GCC port's sources call by name, declared with
 * the SDK's types */
Sint32 buIsReady(Sint32 drive);
Sint32 buStat(Sint32 drive);
Sint32 buIsExistFile(Sint32 drive, const char *file);
Sint32 buFindFirstFile(Sint32 drive, char *name);
Sint32 buFindNextFile(Sint32 drive, char *name);
Sint32 buLoadFile(Sint32 drive, const char *file, void *data, Uint32 blocks);

/* the GCC port's wrappers return the library's result as an int. the two info
 * calls fill the game's record only for a result of 0. both accept a null
 * info */
int card_get_disk_info(int drive, DiskInfo *info);
int card_get_file_info(int drive, const char *file, FileInfo *info);
int card_get_last_error(int drive);
int card_load_file(int drive, const char *file, void *data, unsigned blocks);
int card_is_ready(int drive);
int card_stat(int drive);
/* buIsExistFile's result, which is 0 for a file that exists */
int card_find_file(int drive, const char *file);
int card_get_file_size(int drive, const char *file);
int card_get_disk_free(int drive, int type);
int card_find_exec_file(int drive, char *name);
int card_defrag_disk(int drive, void *work);
int card_set_file_attr(int drive, const char *file, unsigned short header,
                       unsigned char copy);
/* a drive may read or write a buffer it was given until it is idle. the GCC
 * port keeps such a buffer, and frees it then. card_find_retirement_space
 * frees what it can, then returns 1 if it can keep another buffer, and 0 if
 * not */
int card_find_retirement_space(void);
/* free buf at once if drive is idle, and otherwise keep it. it returns 1 once
 * buf is taken, or for a null buf. it returns 0, with buf still the caller's,
 * when it can keep no more */
int card_retire_buffer(int drive, void *buf);
/* free each kept buffer whose drive is idle or has completed an operation */
void card_reap_idle_buffers(void);
#else
/* the original declares the library itself. it writes int for the SDK's
 * Sint32, and the game's records for the SDK's info types. buStat returns 0
 * for an idle drive, and buIsExistFile returns 0 for a file that exists */
int buIsReady(int drive);
int buStat(int drive);
int buIsExistFile(int drive, const char *file);
int buGetFileSize(int drive, const char *file);
int buFindFirstFile(int drive, char *name);
int buFindNextFile(int drive, char *name);
int buGetDiskFree(int drive, int type);
int buFindExecFile(int drive, char *name);
int buDefragDisk(int drive, void *work);
int buSetFileAttr(int drive, const char *file, unsigned short header,
                  unsigned char copy);
int buGetDiskInfo(int drive, DiskInfo *info);
int buGetFileInfo(int drive, const char *file, FileInfo *info);
int buGetLastError(int drive);
int buLoadFile(int drive, const char *file, void *data, unsigned blocks);
#endif
/* allocate the library's work area if there is none, clear cards and return
 * buInit's result, 0 on success. the GCC port returns -1 if the allocation
 * fails */
int start_cards(void);
/* wait out every drive's running command, then shut the library down and
 * free the work area. the GCC port keeps the work area if buExit fails */
void stop_cards(void);
/* return &cards[drive], with drive unchecked. selected_drive's -1 gives a
 * pointer before cards, at no Card */
Card *get_card(int drive);
/* queue a read of file's first SYSTEM_BLOCKS blocks into data, and return
 * buLoadFile's result. data must hold SYSTEM_BLOCKS blocks, 512 bytes each */
int read_card(int drive, const char *file, void *data);
/* queue a write of blocks blocks of data as file, and return buSaveFile's
 * result. the file is stamped with the console's clock and read back to
 * verify it. with allow_copy clear it is marked as not to be copied. the
 * port refuses blocks below 1 with BUD_ERR_INVALID_PARAM */
int write_card(int drive, const char *file, void *data, int blocks,
               int allow_copy);
/* write_card for the card's executable file, through buSaveExecFile. the
 * file takes no copy mark */
int write_card_program(int drive, const char *file, void *data, int blocks);

#endif
