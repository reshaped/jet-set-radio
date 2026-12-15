/* the Maple bus driver as kdapi.c and syhw.c take it. it adds to
 * maple_driver.h the names the driver exports that maple_driver.h leaves
 * out */
#ifndef MPDRV_H
#define MPDRV_H
#include <maple_driver.h>

/* addr, as it is */
void *mpdrv_p2v(void *addr);

/* the frame mpdrv_frame_send sent last */
void *mpdrv_get_lastsendaddr(void);

/* the driver's own record of device, which every frame updates in place */
const struct maple_device *mpdrv_get_device(Sint32 device);

Sint32 mpdrv_set_transagain_ns(Sint32 device);
/* mpdrv_set_end ends the frame as mpdrv_set_end_ns does, with the semaphore
 * taken around it. while the semaphore is held, it changes nothing and
 * returns MPDRV_SEMAPHORE_TAKEN.
 *
 * mpdrv_hreset adds port's reset pattern to the frame being built.
 * mpdrv_set_hreset_ns only calls it, as mpdrv_set_hreset does.
 * mpdrv_sdckbenable adds port's MPDRV_PATTERN_GUN_ON to the frame, and
 * mpdrv_sdckbdisable its MPDRV_PATTERN_GUN_OFF. nothing calls either. each
 * of these four returns 0, and takes no semaphore */
Sint32 mpdrv_set_end(void);
Sint32 mpdrv_hreset(Sint32 port);
Sint32 mpdrv_set_hreset_ns(Sint32 port);
Sint32 mpdrv_sdckbenable(Sint32 port);
Sint32 mpdrv_sdckbdisable(Sint32 port);

#endif
