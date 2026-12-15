#ifndef JGR_BACKUP_H
#define JGR_BACKUP_H

#include "ninja_memory.h"

/* a card stores files in blocks of VMU_BLOCK bytes. a backup file image opens
 * with a header of VMU_HEADER bytes, which includes the icon palette. each
 * icon after it takes ICON_BYTES. the game's images hold one icon and no
 * visual picture, so the payload starts at VMU_HEADER + ICON_BYTES */
enum {
    VMU_BLOCK_SHIFT = 9,
    VMU_BLOCK = 1 << VMU_BLOCK_SHIFT,
    ICON_BYTES = 512,
    VMU_HEADER = 128
};
/* the kinds of file the game keeps on a card, which index save_names.files.
 * build_save_image builds the first four */
enum { SAVE_SYSTEM, SAVE_SMALL, SAVE_LARGE, SAVE_XLARGE, SAVE_NET, SAVE_VM };
enum { GRAFFITI_SMALL, GRAFFITI_LARGE, GRAFFITI_XLARGE, GRAFFITI_NONE };

/* the backup library's BUS_BACKUPFILEHEADER, field for field. the original
 * passes it to buMakeBackupFileImage as it is */
typedef struct {
    char vms_comment[18], boot_comment[34], game_name[16];
    void *palette, *icon;
    unsigned short icon_count, icon_speed;
    void *visual;
    unsigned short visual_type, reserved;
    void *data;
    unsigned size;
} BackupHeader;

/* active is the graffiti size being saved or loaded, or GRAFFITI_NONE for the
 * system file. graffiti holds a buffer for each graffiti size, from syMalloc,
 * which save_work owns. sizes holds each buffer's length in bytes */
typedef struct {
    int active;
    void *graffiti[3];
    int sizes[3];
    int reserved;
    BackupHeader header;
    unsigned char image[0x64400];
} SaveWork;

/* a list of SaveFile entries describes one card file as its parts, in order.
 * size returns a part's length in bytes, and make returns its bytes. an entry
 * of zeros ends the list. the first entry's filename names the file */
typedef struct {
    void *(*make)(void);
    int (*size)(void);
    char *filename;
} SaveFile;

/* save_work.image holds one card file's image at a time. build_save_image
 * builds each file there. the original's load dialog and the graffiti reader
 * read card files into it */
extern SaveWork save_work;
/* make size_index the active graffiti size, and image its buffer. image is
 * blocks blocks from syMalloc, which save_work then owns until free_graffiti
 * or clear_graffiti frees it. the port frees the buffer that image replaces.
 * it ignores a call with an argument out of range, and image stays the
 * caller's */
void set_graffiti(int size_index, void *image, int blocks);
/* free the buffer of size_index, if it has one. only the port zeroes its size
 * too */
void free_graffiti(int size_index);
/* free all three buffers, zero their sizes and set active to GRAFFITI_NONE */
void clear_graffiti(void);
/* the total of the sizes in a SaveFile list, in bytes. the port returns -1
 * for a null or malformed list, or a total past sizeof(save_work.image) */
int save_file_size(SaveFile *file);
#ifdef NONMATCHING
/* in the port, copy each part of a SaveFile list to out, in order. it returns
 * 1 if the parts fill size bytes exactly, and 0 otherwise or if a make returns
 * null */
int write_save_files(char *out, SaveFile *file, unsigned size);
#else
/* in the original, copy each part of a SaveFile list to out, in order, and
 * return 1. out must hold save_file_size(file) bytes */
int write_save_files(char *out, SaveFile *file);
/* copy the other way: each part's bytes go from data to the address its make
 * returns. it returns 1 */
int read_save_files(char *data, SaveFile *file);
#endif
/* start writing the card file that a SaveFile list describes, and return the
 * file's bytes. they come from syMalloc, and the backup library reads them
 * until the write completes. the caller frees them after that. *result is
 * write_card's result, 0 for a write that is queued.
 *
 * the original returns the bytes even when write_card refuses them. for an
 * empty list it returns null and leaves *result unset. the port returns null
 * on any failure, with the bytes freed and *result nonzero */
void *start_save(int drive, SaveFile *file, int *result);

/* build kind's backup file image in save_work.image: the header, the kind's
 * icon, then size bytes of data. kind is SAVE_SYSTEM to SAVE_XLARGE. it
 * returns 1 if the image was built, and 0 if it would pass
 * sizeof(save_work.image) or the backup library refused it. for any other kind,
 * the original builds nothing and returns kind. the port returns 0 for another
 * kind, a null data or a size below 1 */
int build_save_image(int kind, void *data, int size);
#ifdef NONMATCHING
/* check the read_bytes at buf, read from a card, as a backup file image. it
 * returns 1 if the image is whole, its CRC matches and its payload is at least
 * min_payload bytes. *out_data is then the payload's address in buf, and
 * *out_size its size in bytes. otherwise it returns 0 and sets neither. buf
 * must be writable: the CRC check clears the header's crc while it runs */
int validate_backup_payload(void *buf, unsigned read_bytes,
                            unsigned min_payload, void **out_data,
                            unsigned *out_size);
#endif
/* return save_buffer, filled with a shuffled copy of game_settings' first
 * SETTINGS_BYTES. the SHUFFLE_BYTES of key that decode_settings needs follow
 * them. game_settings itself is unchanged */
void *encode_settings(void);
/* undo encode_settings in place. data holds SETTINGS_BYTES and then the
 * SHUFFLE_BYTES of key. if any key byte is 0, it decodes nothing. it zeroes
 * data's first word instead, the signature, which no SETTINGS_SIGNATURE
 * matches. the original writes that word as an int, so data must be 4-byte
 * aligned */
void decode_settings(void *data);
void syFree(void *ptr);

#endif
