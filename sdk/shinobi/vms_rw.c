/* vmsio's card calls, with retries: media information, block read and block
 * write. each makes its card call until a try succeeds, up to
 * _vmsfs_retryCount times after the first.
 *
 * a try that finds the card changed ends the call at once with
 * BUD_ERR_NO_DISK, before any progress report. any other failed try adds 1
 * to the drive's progress_max. once the tries end, the call reports the
 * drive's progress through vmsfs_c_progress, and adds 1 to that progress.
 * it returns BUD_ERR_OK or the last try's error: BUD_ERR_NO_DISK, a
 * write's BUD_ERR_WRITE_ERROR, or a read's BUD_ERR_GENERIC */
#include <sg_xpt.h>
#include <shinobi.h>
#include <vmsfs.h>

#define RETRIES_UNLIMITED (-1)

/* the library exports these data, though no header of the SDK declares them */
/* NOLINTBEGIN(misc-use-internal-linkage) */
/* nonzero, so a try that finds the card changed ends its call */
const Sint32 _vmsfs_strictCheck = 1;
/* the most tries a call makes after its first, or RETRIES_UNLIMITED */
Sint32 _vmsfs_retryCount;
/* NOLINTEND(misc-use-internal-linkage) */

Sint32 vmsfs_setretry(Sint32 count)
{
    return _vmsfs_retryCount = count;
}

Sint32 vmsfs_mediainfo_retry(Sint32 drive, struct vmsfs_media *media)
{
    Sint32 err;
    Sint32 left;
    struct vmsfs_drive *drv;
    struct vmsfs_command *command;

    left = _vmsfs_retryCount;
    do {
        err = vmsio_get_media_info(drive, media);
        if (err == BUD_ERR_OK) {
            break;
        }
        if (_vmsfs_strictCheck) {
            if (err == VMSIO_CHANGED) {
                return BUD_ERR_NO_DISK;
            }
        }
        drv = &buVmsDrive[drive];
        drv->progress_max++;
    } while (left-- != 0 || _vmsfs_retryCount == RETRIES_UNLIMITED);
    drv = &buVmsDrive[drive];
    command = &buVmsCmd[drive];
    vmsfs_c_progress(drive, command->op, drv->progress++, drv->progress_max);
    switch (err) {
    case BUD_ERR_OK:
        return BUD_ERR_OK;
    case (Sint32)BUD_ERR_NO_DISK:
        return BUD_ERR_NO_DISK;
    default:
        return BUD_ERR_GENERIC;
    }
}

Sint32 vmsfs_read_retry(Sint32 drive, Sint32 block, void *buf)
{
    Sint32 err;
    Sint32 left;
    struct vmsfs_drive *drv;
    struct vmsfs_command *command;

    left = _vmsfs_retryCount;
    do {
        err = vmsio_block_read(drive, block, buf);
        if (err == BUD_ERR_OK) {
            break;
        }
        if (_vmsfs_strictCheck) {
            if (err == VMSIO_CHANGED) {
                return BUD_ERR_NO_DISK;
            }
        }
        drv = &buVmsDrive[drive];
        drv->progress_max++;
    } while (left-- != 0 || _vmsfs_retryCount == RETRIES_UNLIMITED);
    drv = &buVmsDrive[drive];
    command = &buVmsCmd[drive];
    vmsfs_c_progress(drive, command->op, drv->progress++, drv->progress_max);
    switch (err) {
    case BUD_ERR_OK:
        return BUD_ERR_OK;
    case (Sint32)BUD_ERR_NO_DISK:
        return BUD_ERR_NO_DISK;
    default:
        return BUD_ERR_GENERIC;
    }
}

Sint32 vmsfs_write_retry(Sint32 drive, Sint32 block, const void *buf)
{
    Sint32 err;
    Sint32 left;
    struct vmsfs_drive *drv;
    struct vmsfs_command *command;

    left = _vmsfs_retryCount;
    do {
        err = vmsio_block_write(drive, block, buf);
        if (err == BUD_ERR_OK) {
            break;
        }
        if (_vmsfs_strictCheck) {
            if (err == VMSIO_CHANGED) {
                return BUD_ERR_NO_DISK;
            }
        }
        drv = &buVmsDrive[drive];
        drv->progress_max++;
    } while (left-- != 0 || _vmsfs_retryCount == RETRIES_UNLIMITED);
    drv = &buVmsDrive[drive];
    command = &buVmsCmd[drive];
    vmsfs_c_progress(drive, command->op, drv->progress++, drv->progress_max);
    switch (err) {
    case BUD_ERR_OK:
        return BUD_ERR_OK;
    case (Sint32)BUD_ERR_NO_DISK:
        return BUD_ERR_NO_DISK;
    case (Sint32)BUD_ERR_WRITE_ERROR:
        return BUD_ERR_WRITE_ERROR;
    default:
        return BUD_ERR_GENERIC;
    }
}
