/* the VMS file system's card calls, through Kaede, the Maple bus driver's
 * interface */
#include <kaede.h>
#include <sg_xpt.h>
#include <shinobi.h>
#ifdef NONMATCHING
#include <sh4zam/shz_mem.h>
#endif
#include <vmsfs.h>

#define BLOCK_SIZE 512
/* the bytes in a word of a command or a response */
#define WORD_SIZE 4
/* where the data starts in a KDD_RES_DATATRANSFER response */
#define TRANSFER_DATA_AT (2 * WORD_SIZE)
/* where a block read's response holds the bytes read: one word into its
 * data */
#define READ_DATA_AT (TRANSFER_DATA_AT + WORD_SIZE)
/* the media information's layout: each INFO_ is a field's offset in bytes
 * from TRANSFER_DATA_AT. INFO_ICON holds a byte, the icon's number, and then
 * another byte. every other field is a word in the card's byte order */
#define INFO_LAST_BLOCK 0
#define INFO_PARTITION 2
#define INFO_SYSTEM_BLOCK 4
#define INFO_FAT_BLOCK 6
#define INFO_FAT_SIZE 8
#define INFO_DIR_BLOCK 10
#define INFO_DIR_SIZE 12
#define INFO_ICON 14
#define INFO_SPARE_BLOCK 16
#define INFO_SPARE_SIZE 18
#define INFO_EXEC_BLOCK 20
/* the size vmsio_get_media_info gives every card's executable area, in
 * blocks */
#define EXEC_BLOCKS 128
/* the partition every command here names */
#define PARTITION 0

extern void vmsfs_memcpyl(void *dst, const void *src, Sint32 size);

static const Sint32 drive_devices[VMSFS_DRIVES] = {
    KDD_DEV_A1, KDD_DEV_A2, KDD_DEV_B1, KDD_DEV_B2,
    KDD_DEV_C1, KDD_DEV_C2, KDD_DEV_D1, KDD_DEV_D2};
/* a hook that can replace a write's result, or null. vmsio_block_write
 * calls it once the card has given the result. a nonzero return puts
 * *response in place of the card's response code. vmsio_block_write never
 * reads *errcode. nothing gives the hook a function */
Sint32 (*vmsio_sim_error)(Sint32 drive, Sint32 block, Uint8 *response,
                          Sint32 *errcode) = NULL;
void vmsio_init(void)
{
    vmsio_sim_error = NULL;
}

void vmsio_exit(void)
{
}

Sint32 vmsio_get_media_info(Sint32 drive, struct vmsfs_media *media)
{
    Sint32 device;
    Sint32 seq;
    const KDS_DEVICE *dev;
    const KDS_DEVICEINFO *info;
    KDS_STORAGEINFO storage;
    Uint8 *data;

    device = drive_devices[drive];
    dev = kdGetDevice(device);
    info = kdGetDeviceInfo(device);
    if (!dev->on) {
        goto gone;
    }
    if (!(info->function & KDD_FUNC_STORAGE)) {
        goto gone;
    }
    kdRecognizeChanged(device);
again:
    for (;;) {
        dev = kdGetDevice(device);
        seq = kdSetGetMediaInfo(device, KDD_FUNC_STORAGE, PARTITION);
        if (seq >= 0) {
            break;
        }
        vmsfb_sleep();
    }
    for (;;) {
        if (kdGetStatus(device, seq)) {
            break;
        }
        vmsfb_sleep();
    }
    dev = kdGetDevice(device);
    if (kdIsChanged(device)) {
        vmsfb_sleep();
        return VMSIO_CHANGED;
    }
    data = (Uint8 *)dev->recvdata + TRANSFER_DATA_AT;
    switch (dev->response) {
    case KDD_RES_DATATRANSFER:
        break;
    case KDD_RES_TRANSMITAGAIN:
        goto again;
    default:
        return BUD_ERR_NO_DISK;
    }
    media->last_block = _vm->get_word(data, INFO_LAST_BLOCK);
    media->partition = _vm->get_word(data, INFO_PARTITION);
    media->system_block = _vm->get_word(data, INFO_SYSTEM_BLOCK);
    media->fat_block = _vm->get_word(data, INFO_FAT_BLOCK);
    media->fat_size = _vm->get_word(data, INFO_FAT_SIZE);
    media->dir_block = _vm->get_word(data, INFO_DIR_BLOCK);
    media->dir_size = _vm->get_word(data, INFO_DIR_SIZE);
    media->spare_block = _vm->get_word(data, INFO_SPARE_BLOCK);
    media->spare_size = _vm->get_word(data, INFO_SPARE_SIZE);
    media->exec_block = _vm->get_word(data, INFO_EXEC_BLOCK);
    media->exec_size = EXEC_BLOCKS;
    media->icon = data[INFO_ICON];
    media->unk_28 = data[INFO_ICON + 1];
    media->last_byte = BLOCK_SIZE - 1;
    info = kdGetDeviceInfo(device);
    if (kdDevGetStorageInfo(&storage, info) < 0) {
        goto gone;
    }
    /* @bug a card whose description gives a read or write count of 0 makes
     * the original divide by zero below */
#ifdef NONMATCHING
    if (!storage.readcount || !storage.writecount) {
        goto gone;
    }
#endif
    media->read_phases = storage.readcount;
    media->write_phases = storage.writecount;
    media->read_bytes = BLOCK_SIZE / storage.readcount;
    media->write_bytes = BLOCK_SIZE / storage.writecount;
    return BUD_ERR_OK;
gone:
    vmsfb_sleep();
    return BUD_ERR_NO_DISK;
}

Sint32 vmsio_block_read(Sint32 drive, Sint32 block, void *buf)
{
    Sint32 count;
    Sint32 device;
    Sint32 seq;
    Sint32 phase;
    Uint8 *dst;
    const KDS_DEVICE *dev;
    Uint8 *data;
    struct vmsfs_drive *drv;

    drv = &buVmsDrive[drive];
    if (!vmsio_ismount(drive)) {
        vmsfb_sleep();
        return BUD_ERR_NO_DISK;
    }
    device = drive_devices[drive];
    (void)kdGetDevice(device);
    dst = buf;
    for (count = 0, phase = 0; count < drv->media->read_phases;
         count++, phase++) {
    again:
        for (;;) {
            if (kdIsChanged(device)) {
                return VMSIO_CHANGED;
            }
            seq = kdSetBlockRead(device, KDD_FUNC_STORAGE, PARTITION, phase,
                                 block);
            if (seq >= 0) {
                break;
            }
            vmsfb_sleep();
        }
        while (1) {
            if (kdGetStatus(device, seq)) {
                break;
            }
            vmsfb_sleep();
        }
        dev = kdGetDevice(device);
        if (kdIsChanged(device)) {
            return VMSIO_CHANGED;
        }
        data = dev->recvdata;
        switch (dev->response) {
        case KDD_RES_DATATRANSFER:
            break;
        case KDD_RES_TRANSMITAGAIN:
            goto again;
        case KDD_RES_FILEERROR:
            return BUD_ERR_GENERIC;
        default:
            return BUD_ERR_NO_DISK;
        }
#ifdef NONMATCHING
        shz_memcpy4(dst, data + READ_DATA_AT, drv->media->read_bytes);
#else
        vmsfs_memcpyl(dst, data + READ_DATA_AT, drv->media->read_bytes);
#endif
        dst += drv->media->read_bytes;
    }
    return BUD_ERR_OK;
}

Sint32 vmsio_block_write(Sint32 drive, Sint32 block, const void *buf)
{
    Sint32 count;
    Sint32 device;
    Sint32 seq;
    Sint32 phase;
    const Uint8 *src;
    const KDS_DEVICE *dev;
    /* NOLINTNEXTLINE(clang-diagnostic-unused-but-set-variable) */
    Uint8 *data;
    struct vmsfs_drive *drv;
    Uint8 response;
    Sint32 errcode;
    Sint32 size;

    drv = &buVmsDrive[drive];
    if (!vmsio_ismount(drive)) {
        vmsfb_sleep();
        return BUD_ERR_NO_DISK;
    }
    device = drive_devices[drive];
    (void)kdGetDevice(device);
    src = buf;
    size = drv->media->write_bytes;
    for (count = 0, phase = 0; count < drv->media->write_phases;
         count++, phase++) {
    again:
        for (;;) {
            if (kdIsChanged(device)) {
                return VMSIO_CHANGED;
            }
            seq = kdSetBlockWrite(device, KDD_FUNC_STORAGE, PARTITION, phase,
                                  block, src, size / WORD_SIZE);
            if (seq >= 0) {
                break;
            }
            vmsfb_sleep();
        }
        for (;;) {
            if (kdGetStatus(device, seq)) {
                break;
            }
            vmsfb_sleep();
        }
        dev = kdGetDevice(device);
        if (kdIsChanged(device)) {
            return VMSIO_CHANGED;
        }
        data = dev->recvdata;
        switch (dev->response) {
        case KDD_RES_DEVICEREPLY:
            break;
        case KDD_RES_TRANSMITAGAIN:
            goto again;
        default:
            return BUD_ERR_NO_DISK;
        }
        src += size;
    }
last_error:
    for (;;) {
        if (kdIsChanged(device)) {
            return VMSIO_CHANGED;
        }
        seq = kdSetGetLastError(device, KDD_FUNC_STORAGE, PARTITION, phase,
                                block);
        if (seq >= 0) {
            break;
        }
        vmsfb_sleep();
    }
    do {
        if (kdGetStatus(device, seq)) {
            break;
        }
        vmsfb_sleep();
    } while (1);
    dev = kdGetDevice(device);
    if (kdIsChanged(device)) {
        return VMSIO_CHANGED;
    }
    if (vmsio_sim_error) {
        if (!vmsio_sim_error(drive, block, &response, &errcode)) {
            response = dev->response;
            errcode = dev->errcode;
        }
    } else {
        response = dev->response;
        errcode = dev->errcode;
    }
    switch (response) {
    case KDD_RES_DEVICEREPLY:
        return BUD_ERR_OK;
    case KDD_RES_TRANSMITAGAIN:
        goto last_error;
    case KDD_RES_FILEERROR:
        return BUD_ERR_WRITE_ERROR;
    default:
        return BUD_ERR_NO_DISK;
    }
}

Sint32 vmsfs_memcmp(const void *buf1, const void *buf2)
{
    int i;
    int differ;

    differ = 0;
    for (i = 0; i < BLOCK_SIZE;
         i++, buf1 = (const Uint8 *)buf1 + 1, buf2 = (const Uint8 *)buf2 + 1) {
        if (*(const Uint8 *)buf1 != *(const Uint8 *)buf2) {
            differ = -1;
        }
    }
    return differ;
}

/* whether the drive holds any storage device */
Sint32 vmsio_isready(Sint32 drive)
{
    Sint32 device = drive_devices[drive];
    const KDS_DEVICE *dev = kdGetDevice(device);
    const KDS_DEVICEINFO *info = kdGetDeviceInfo(device);

    if (!dev->on || !(info->function & KDD_FUNC_STORAGE)) {
        return false;
    }
    return true;
}

/* whether the drive still holds the storage device vmsio_get_media_info
 * last recognized there */
Sint32 vmsio_ismount(Sint32 drive)
{
    Sint32 device;
    const KDS_DEVICE *dev;
    const KDS_DEVICEINFO *info;

    device = drive_devices[drive];
    dev = kdGetDevice(device);
    info = kdGetDeviceInfo(device);
    if (!dev->on) {
        return false;
    }
    if (kdIsChanged(device)) {
        return false;
    }
    if (!(info->function & KDD_FUNC_STORAGE)) {
        return false;
    }
    return true;
}
