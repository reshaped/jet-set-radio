/* the setters of the app root record, which gdfs.c reads, and an exit through
 * the boot ROM */
#include <sg_xpt.h>

/* the app root record, in low memory. APP_ROOT_NAME names a directory that
 * stands in for the disc's root, in APP_ROOT_NAME_SIZE bytes padded with
 * spaces. APP_MODE is APP_ROOT_SET where the record names an app root, and
 * APP_TRACK is a track number */
#define APP_ROOT_NAME ((Sint8 *)0x8c0080f0)
#define APP_ROOT_NAME_SIZE 12
#define APP_MODE (*(Sint8 *)0x8c0080fc)
#define APP_ROOT_SET 1
#define APP_TRACK (*(Sint8 *)0x8c0080fd)
#define APP_TRACK_MIN 4
#define APP_TRACK_MAX 99
/* the two modes syDdsExit takes for no app root. sg_sybt.c's syBtExit takes
 * every mode but APP_ROOT_SET for none */
#define APP_ROOT_BLANK ' '
#define APP_ROOT_NONE 0
/* the boot ROM's entry, through a pointer in low memory, and two of the
 * function numbers it takes. what BOOT_UNK_3 does is unknown */
#define BOOT_SYSTEM (*(Sint32(**)(Sint32 func))0x8c0000e0)
#define BOOT_EXIT 1
#define BOOT_UNK_3 3

#define UNK_8C000064 (*(void **)0x8c000064)
#define UNK_8C008000 ((void *)0x8c008000)

/* set the record's directory to dir, padded with spaces, and its mode to
 * APP_ROOT_SET, and return 0. a dir of APP_ROOT_NAME_SIZE characters or more
 * returns -1 and leaves the mode as it was. the record's directory then holds
 * dir's first APP_ROOT_NAME_SIZE characters */
Sint32 syDdsSetAppDir(Sint8 *dir);
/* set the record's track, and return 0, or -1 for a track outside
 * APP_TRACK_MIN to APP_TRACK_MAX */
Sint32 syDdsSetAppTno(Sint8 track);
void syDdsExit(void);

/* the library exports this build stamp, which no header declares */
/* NOLINTNEXTLINE(misc-use-internal-linkage) */
const char *const sygDdsBuild = "\nsyDds Ver 1.00 Build:Mar 19 1999 10:45:01\n";

Sint32 syDdsSetAppDir(Sint8 *dir)
{
    Sint8 *in = dir;
    Sint8 *out = APP_ROOT_NAME;
    /* i is volatile for the bytes alone. it keeps i on the stack, where each
     * test and each increment loads it again */
    volatile Sint32 i;

    for (i = 0; i < APP_ROOT_NAME_SIZE; ++i) {
        *out = *in;
        if (!*in) {
            break;
        } else {
            ++out;
            ++in;
        }
    }

    if (i >= APP_ROOT_NAME_SIZE) {
        return -1;
    } else {
        while (i < APP_ROOT_NAME_SIZE) {
            *out++ = ' ';
            ++i;
        }
        APP_MODE = APP_ROOT_SET;
        return 0;
    }
}

Sint32 syDdsSetAppTno(Sint8 track)
{
    if (track > APP_TRACK_MAX || track < APP_TRACK_MIN) {
        return -1;
    }
    APP_TRACK = track;
    return 0;
}

void syDdsExit(void)
{
    Sint8 mode = APP_MODE;

    if (mode == APP_ROOT_BLANK || mode == APP_ROOT_NONE) {
        BOOT_SYSTEM(BOOT_EXIT);
    } else {
        UNK_8C000064 = UNK_8C008000;
        BOOT_SYSTEM(BOOT_UNK_3);
    }
}
