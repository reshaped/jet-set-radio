/* the exit and the disc check, both through the boot ROM */
#include <sg_xpt.h>
#include <shinobi.h>

/* the boot ROM's entry, through a pointer in low memory, and the function
 * numbers it takes. what BOOT_UNK_3 does is unknown */
#define BOOT_SYSTEM (*(Sint32(**)(Sint32 func))0x8c0000e0)
#define BOOT_EXIT 1
#define BOOT_CHECK_DISC 2
#define BOOT_UNK_3 3

/* the app root record's mode, in low memory. sg_syDds.c's syDdsSetAppDir
 * sets it to APP_ROOT_SET with the directory it stores */
#define APP_MODE (*(Uint8 *)0x8c0080fc)
#define APP_ROOT_SET 1
/* UNK_8C0080FE is the byte after the app root record's track */
#define UNK_8C0080FE (*(Uint8 *)0x8c0080fe)
#define UNK_8C008000 ((char *)0x8c008000)
#define UNK_8C000064 (*(char **)0x8c000064)
#define UNK_8C008300 ((void (*)(void))0x8c008300)

/* the library exports this build stamp, which no header declares */
/* NOLINTBEGIN(misc-use-internal-linkage) */
const char *const sygBtBuild = "\nsyBt Ver 1.06 Build:May 26 1999 13:59:55\n";
/* NOLINTEND(misc-use-internal-linkage) */

void syBtExit(void)
{
    if (APP_MODE == APP_ROOT_SET) {
        if (UNK_8C0080FE == 1) {
            UNK_8C008300();
        } else {
            UNK_8C000064 = UNK_8C008000;
            BOOT_SYSTEM(BOOT_UNK_3);
        }
    } else {
        BOOT_SYSTEM(BOOT_EXIT);
    }
}

Sint32 syBtCheckDisc(void)
{
    syCachePurgeAll();
    return BOOT_SYSTEM(BOOT_CHECK_DISC);
}
