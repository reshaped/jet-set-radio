#ifndef JGR_SAVE_METADATA_H
#define JGR_SAVE_METADATA_H

#include "save/backup.h"

/* the strings of the game's card files. files holds their filenames, by
 * SAVE_ kind. system, small, large and xlarge are the comments the VMU shows
 * for a file. the _boot fields are the comments the boot ROM shows.
 * number_format formats a prompt's block count. unnamed_program is the name a
 * prompt shows for a card's program when buFindExecFile gives none */
typedef struct {
    char files[6][13];
#if defined(JGR_JP)
    char system[11], system_boot[33];
    char small[15], small_boot[30];
    char large[15], large_boot[28];
    char xlarge[15], xlarge_boot[32];
#elif defined(JGR_EU)
    char system[11], system_boot[19];
    char small[15], small_boot[18];
    char large[15], large_boot[18];
    char xlarge[15], xlarge_boot[19];
#else
    char system[11], system_boot[21];
    char small[15], small_boot[20];
    char large[15], large_boot[20];
    char xlarge[15], xlarge_boot[21];
#endif
    char number_format[3], unnamed_program[10];
    int reserved;
} SaveNames;

/* an icon: 32 rows of 32 pixels, each a 4-bit index into its palette's 16
 * colors */
typedef unsigned char IconPixels[32][16];

/* one int for each graffiti size, GRAFFITI_SMALL first */
typedef struct {
    int values[3];
} GraffitiList;

/* graffiti_banks holds each size's GraffitiBank, which update_load passes to
 * start_texture_transition. graffiti_masks holds that bank's CaptureMask.
 * graffiti_texture_groups and graffiti_texture_masks hold the same values */
extern GraffitiList graffiti_banks;
extern GraffitiList graffiti_masks;
extern SaveNames save_names;
extern SaveFile system_files[2];
extern SaveFile small_files[2];
extern SaveFile large_files[2];
extern SaveFile xlarge_files[2];
extern unsigned short system_palette[];
extern unsigned short small_palette[];
extern unsigned short large_palette[];
extern unsigned short xlarge_palette[];
extern IconPixels system_icon;
extern IconPixels small_icon;
extern IconPixels large_icon;
extern IconPixels xlarge_icon;

/* the make and size of each SaveFile list's one part. a make builds its
 * file's backup image in save_work.image and returns that address. its size
 * returns the image's length in bytes before padding: header, icon and
 * payload. the port's make returns null if the image can't be built */
void *make_system(void);
int system_size(void);
#ifdef NONMATCHING
/* decode a system file's payload, size bytes at data, into game_settings. it
 * returns 1 if it did. it returns 0, with game_settings unchanged, unless data
 * holds a whole GameSettings signed with this release's SETTINGS_SIGNATURE.
 * De La keeps its own network_data where the file's is empty.
 * on the Dreamcast, the port takes its preferences from the bytes after the
 * settings */
int load_system(const unsigned char *data, unsigned size);
#endif
/* a graffiti pair's payload is save_work's buffer for its size. the port's
 * size returns -1 for no buffer, or for one too long for save_work.image */
void *make_small(void);
int small_size(void);
void *make_large(void);
int large_size(void);
void *make_xlarge(void);
int xlarge_size(void);

#endif
