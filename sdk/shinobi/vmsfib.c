/* the VMS file system's fiber server, which runs each drive's fiber. nothing
 * calls vmsfb_exit or vmsfb_end. the server and its fibers last until the
 * next vmsfb_init, whose rfInitSystem frees both fiber servers */
#include <rfiber.h>
#include <sg_xpt.h>
#include <vmsfs.h>

static struct rf_server *vmsfs_server;

struct rf_server *vmsfb_init(void)
{
    rfInitSystem();
    vmsfs_server = rfCreateServer(VMSFS_DRIVES);
    return vmsfs_server;
}

Sint32 vmsfb_create(void (*func)(void), void *stack, Sint32 size)
{
    return rfCreateFiber(vmsfs_server, func, stack, size);
}

void vmsfb_exec(void)
{
    rfExecFiberServer(vmsfs_server);
}

void vmsfb_exit(void)
{
    rfDestroyServer(vmsfs_server);
}

void vmsfb_sleep(void)
{
    rfSleepVFiber();
}

void vmsfb_end(void)
{
    rfEndFiber();
}
