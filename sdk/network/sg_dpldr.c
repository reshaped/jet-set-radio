/* the handoff to Passport, the browser, through its loader on the disc */
#include <sg_xpt.h>
#include <shinobi.h>

#define LOADER_ADDRESS 0x8c008300

/* the game, not the SDK, defines it */
void sbExitSystem(void);

/* LoadLoader returns 1 only if the code it starts at address returns. after
 * a failed open or read, it calls syBtExit before it starts the code. if
 * syBtExit returns, the code starts all the same. mode is unread */
int LoadLoader(const char *filename, void *address, int mode)
{
    GDFS file;
    Sint32 sectors;
    int error = 0;

    gdFsChangeDir("/");
    file = gdFsOpen(filename, NULL);
    if (file != NULL) {
        gdFsGetFileSctSize(file, &sectors);
        if (gdFsRead(file, sectors, address) != 0) {
            error = -1;
        }
        gdFsClose(file);
    } else {
        error = -1;
    }

    sbExitSystem();
    if (error != 0) {
        syBtExit();
    }
    ((void (*)(void))address)();
    return 1;
}

int SwitchToPassport(void)
{
    return LoadLoader("sg_dpldr.bin", (void *)LOADER_ADDRESS, 1);
}
