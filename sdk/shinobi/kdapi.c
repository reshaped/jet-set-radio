/* Kaede's calls and interrupt handlers, over the Maple bus driver that
 * maple_driver.h declares */
#include <kaede.h>
#include <machine.h>
#include <mpdrv.h>
#include <sg_chain.h>
#include <sg_xpt.h>
#include <string.h>

/* the system bus's interrupt registers: the normal and error status, and the
 * normal mask at level 4. a 1 written to a status bit clears it */
#define INT_STATUS (*(volatile Uint32 *)0xa05f6900)
#define INT_ERROR_STATUS (*(volatile Uint32 *)0xa05f6908)
#define INT_LEVEL4_MASK (*(volatile Uint32 *)0xa05f6920)
/* the Maple bits of INT_STATUS and INT_LEVEL4_MASK */
#define INT_MAPLE_DMA_END 0x1000
#define INT_MAPLE_VBLANK_OVER 0x2000
/* the four Maple bits of INT_ERROR_STATUS */
#define INT_MAPLE_ERRORS 0xf00
#define INT_MAPLE_ERROR(n) (0x800 >> (n))

/* the video chip's registers */
#define BORDER_COLOR (*(volatile Uint32 *)0xa05f8040)
/* where a light gun last saw the beam. FIELD_BITS masks x, and y once
 * shifted down by GUN_Y_SHIFT */
#define GUN_POSITION (*(volatile Uint32 *)0xa05f80c4)
#define GUN_Y_SHIFT 16
/* FIELD_BITS masks the line a vertical blank starts on */
#define SYNC_VBLANK (*(volatile Uint32 *)0xa05f80dc)
/* a 1 in the VIDEO_BLANK bit fills the screen with BORDER_COLOR */
#define VIDEO_CONTROL (*(volatile Uint32 *)0xa05f80e8)
#define VIDEO_BLANK 0x8
/* FIELD_BITS masks the scan line */
#define SYNC_STATUS (*(volatile Uint32 *)0xa05f810c)
#define FIELD_BITS 0x3ff

/* the size kdInitSystem passes mpdrv_init for each buffer, which mpdrv_init
 * ignores */
#define BUFFER_SIZE 0xc000

#define HANDLERS 32
/* how many handlers kd_setup chains to the system's events */
#define CHAINS 4
/* how many callback slots each device has in kdgCbTbl */
#define DEVICE_SLOTS 2

/* what the Maple DMA under way sends, as kdgDmaType holds it: a frame, or
 * kdExecGun's light gun pattern */
#define DMA_FRAME 0
#define DMA_GUN 1
/* kdExecGun's table starts on a TABLE_ALIGN-byte boundary, where an address
 * has its TABLE_OFFSET_BITS clear */
#define TABLE_ALIGN 32
#define TABLE_OFFSET_BITS 31UL

/* a light gun's controller condition starts with the buttons' low byte.
 * GUN_TRIGGER is the trigger's bit there, the A button's, and a pull clears
 * it */
#define GUN_TRIGGER 0x04

/* an fd word gives a block's size in units of BLOCK_UNIT bytes, less one */
#define BLOCK_UNIT 32

/* kdgErrFunc's type. where says which call met the error: KD_IN_SEND for
 * kdSendFrame, and KD_IN_RECV for kdRecvFrame. err is a KD_ERR_ code.
 * vbin_count is kdgSystemInfo.vbin_count at the error. detail is
 * INT_ERROR_STATUS for a bus error, and the failed mpdrv_ call's result for
 * any other */
typedef void (*kd_err_func)(Sint32 where, Sint32 err, Sint32 vbin_count,
                            Sint32 detail);
#define KD_IN_SEND 1
#define KD_IN_RECV 2
/* KD_ERR_BUS(n) reports the bus's error INT_MAPLE_ERROR(n). kdSendFrame
 * reports each that is pending, then receives the frame and sends the next.
 * KD_ERR_SEND_AGAIN reports a failure of that send, and KD_ERR_SEND of any
 * other */
#define KD_ERR_BUS(n) (-2 - (n))
#define KD_ERR_SEND_AGAIN (-6)
#define KD_ERR_SEND (-7)
/* a receive's failure for any reason but a held semaphore */
#define KD_ERR_RECV (-8)

/* a callback slot. once kdGetStatus returns 1 for device and seqno,
 * kdRecvFrame empties the slot and calls func. a slot with a null func is
 * empty */
struct kd_callback {
    Sint32 device;
    Sint32 seqno;
    KD_CALLBACK func;
};

/* the library exports these functions and the kdg data down to kdgTriggerNew.
 * no header of the SDK declares any of them but kdgGunModeTimeout */
/* NOLINTBEGIN(misc-use-internal-linkage) */
void kdVbInHandler(void *arg);
void kdDmaEndHandler0(void *arg);
void kdExecGun(void);
void kdDmaEndHandler1(void *arg);
void kdVbOverHandler(void *arg);

/* the chain priorities kd_setup gives kdVbInHandler, kdDmaEndHandler0,
 * kdDmaEndHandler1 and kdVbOverHandler, in that order */
const Uint32 kdgChLevel[CHAINS] = {56, 1, 64, 1};
const Sint32 kdgGunModeTimeout = 300;
static const Uint8 kd_root_devices[MPDRV_PORTS] = {KDD_DEV_A0, KDD_DEV_B0,
                                                   KDD_DEV_C0, KDD_DEV_D0};
static const char kd_no_semaphore[40] =
    "***FATAL ERROR:Cannot get semaphore!\n";
const char kdgBuild[] = "\nkd Ver 1.48 Build:Jul 30 1999 14:59:52\n";

/* syChainAddHandler's numbers for the handlers kd_setup chains, in
 * kdgChLevel's order */
SYCHAIN kdgChID[CHAINS];
void (*kdgHandler[HANDLERS])(void); /* kdSetHandler's handlers */
KDS_DEVICE kdgDevice[KDD_DEV_MAX];
KDS_SYSTEMINFO kdgSystemInfo;
/* the function Kaede reports an error to, or null. kd_setup clears it, and
 * nothing else writes it */
kd_err_func kdgErrFunc;
Sint32 (*kdgGunCallback)(void); /* kdSetGunCallback's function */
/* a device's slots start at kdgCbTbl[DEVICE_SLOTS * device]. kdSetCallback
 * takes the first while a frame awaits receipt, and the second once it is
 * received */
struct kd_callback kdgCbTbl[DEVICE_SLOTS * KDD_DEV_MAX];
/* nonzero once kdInitSystem or kdInitSystemEx has run, whatever its result.
 * until then kdSendFrame sends nothing. kdExitSystem leaves it set */
Uint32 kdgInitialized;
/* the entry, 0 or 1, of each of kdgSystemInfo's [KD_FRAMES] arrays that the
 * frame on the bus fills. kdRecvFrame flips it at each frame received */
Uint32 kdgSurface;
/* the border color that KDD_MODE_AUTOFLASH's fill replaced, which
 * kdSendFrame puts back */
Uint32 kdgBorder;
Uint32 kdgFlashFlag; /* 1 while KDD_MODE_AUTOFLASH's fill shows */
/* the port whose light gun kdExecGun is to read, plus 1, or 0 for none */
Uint32 kdgGunReadPort;
/* the port whose light gun latched for the last send, or -1 for none */
Sint32 kdgGunLatchedPort;
/* the port whose light gun kdExecGun asked for, plus 1, or 0 for none */
Sint32 kdgGunReqPort;
/* the position kdSendFrame last read from GUN_POSITION, x then y */
Sint32 kdgGunPosition[2];
Sint32 kdgGunFlashTime[2]; /* nothing reads or writes it */
/* how many of KDD_MODE_AUTOFLASH's fills have started since kd_setup */
Uint32 kdgGunFlashCount;
Uint32 kdgDmaType; /* a DMA_ value */
/* how many of kdExecGun's DMAs have ended since kd_setup */
Uint32 kdgSDCKBCount;
/* room for kdExecGun's table, the one word of its pattern. the table lies at
 * the first TABLE_ALIGN-byte boundary past the array's start */
Uint32 kdgSDCKBEnableWork[16];
/* kdgTriggerOld and kdgTriggerNew hold each port's trigger bit, GUN_TRIGGER
 * or 0. kdgTriggerOld has the bit the scan before last found, and
 * kdgTriggerNew the last scan's */
Uint8 kdgTriggerOld[MPDRV_PORTS];
Uint8 kdgTriggerNew[MPDRV_PORTS];
/* NOLINTEND(misc-use-internal-linkage) */

void kdVbInHandler(void *arg)
{
    kdgSystemInfo.vbin_count++;
    kdSendFrame();
}

/* the end of kdExecGun's DMA comes here too, and is only counted. the
 * handler masks every interrupt, and leaves them masked */
void kdDmaEndHandler0(void *arg)
{
    Sint32 slot;
    void (*handler)(void);

    set_imask(IMASK_ALL);
    if (kdgDmaType == DMA_FRAME) {
        kdgSystemInfo.dmaend_count++;
        kdRecvFrame();
        kdExecGun();
        for (slot = 0; slot < HANDLERS; slot++) {
            if (kdgHandler[slot] != NULL) {
                handler = kdgHandler[slot];
                handler();
            }
        }
    } else {
        kdgDmaType = DMA_FRAME;
        kdgSDCKBCount++;
    }
}

/* have the light gun on the port kdgGunReadPort names latch GUN_POSITION,
 * which the next kdSendFrame reads. it also forces a get condition command
 * for the gun, whatever the gun has queued. its response carries the gun's
 * trigger */
void kdExecGun(void)
{
    Sint32 port;
    Uint32 table;
    Uint32 *command;
    Uint32 func;

    if (kdgGunReadPort == 0) {
        return;
    }
    port = kdgGunReadPort - 1;
    table = ((Uint32)kdgSDCKBEnableWork & PHYSICAL & ~TABLE_OFFSET_BITS) +
            TABLE_ALIGN;
    command = (Uint32 *)(table | P2);
    *command =
        MPDRV_LAST_HEADER | MPDRV_PATTERN_GUN_ON | MPDRV_HEADER_PORT(port);
    kdgDmaType = DMA_GUN;
    _mp->reg[MPDRV_REG_DMA_TABLE] = table;
    _mp->reg[MPDRV_REG_DMA_START] = 1;
    func = KDD_FUNC_CONTROLLER;
    mpdrv_setcmd_force(port * MPDRV_PORT_DEVICES, MPDRV_CMD_GETCOND, &func, 1,
                       NULL, 0);
    kdgGunReqPort = kdgGunReadPort;
}

/* kd_setup chains it behind kdDmaEndHandler0 on the same event, so the
 * interrupt clears only after kdDmaEndHandler0 has run */
void kdDmaEndHandler1(void *arg)
{
    INT_STATUS = INT_MAPLE_DMA_END;
}

void kdVbOverHandler(void *arg)
{
    kdgSystemInfo.total_vover_count++;
    kdgSystemInfo.vover_count[kdgSurface]++;
    INT_STATUS = INT_MAPLE_VBLANK_OVER;
}

static void kd_publish_devices(void)
{
    Sint32 i;
    KDS_DEVICE *dev = kdgDevice;
    const struct maple_device *device = _mp->device;

    for (i = 0; i < KDD_DEV_MAX; i++, dev++, device++) {
        dev->on = device->on;
        dev->old = device->old;
        dev->connect = device->connect;
        dev->remove = device->remove;
        dev->recvdata = device->recvdata;
        dev->response = device->response;
        dev->dst_ap = device->dst_ap;
        dev->src_ap = device->src_ap;
        dev->datasize = device->datasize;
        dev->errcode = device->errcode;
    }
}

static void kd_setup(void)
{
    kdgChID[0] = syChainAddHandler(SYD_CHAIN_EVENT_IML6_VBLANK, kdVbInHandler,
                                   kdgChLevel[0], NULL);
    kdgChID[1] = syChainAddHandler(SYD_CHAIN_EVENT_IML4_MPDMAE,
                                   kdDmaEndHandler0, kdgChLevel[1], NULL);
    kdgChID[2] = syChainAddHandler(SYD_CHAIN_EVENT_IML4_MPDMAE,
                                   kdDmaEndHandler1, kdgChLevel[2], NULL);
    kdgChID[3] = syChainAddHandler(SYD_CHAIN_EVENT_IML4_MPVOVR, kdVbOverHandler,
                                   kdgChLevel[3], NULL);
    kdgErrFunc = NULL;
    kdgSurface = 0;
    kdgBorder = 0;
    kdgFlashFlag = 0;
    kdgGunReadPort = 0;
    kdgGunReqPort = 0;
    kdgGunLatchedPort = -1;
    kdgGunFlashCount = 0;
    kdgDmaType = DMA_FRAME;
    kdgSDCKBCount = 0;
    memset(&kdgSystemInfo, 0, sizeof(kdgSystemInfo));
    memset(kdgDevice, 0, sizeof(kdgDevice));
    memset(kdgCbTbl, 0, sizeof(kdgCbTbl));
    memset(kdgHandler, 0, sizeof(kdgHandler));
}

Sint32 kdInitSystem(void *recvbuf, void *sendbuf)
{
    Uint32 mask = get_imask();
    Sint32 err;

    set_imask(IMASK_ALL);
    _mp_SemaphoreAddress = (char *)((Uint32)_mp_SemaphoreAddress | P2);
    kd_setup();
    err = mpdrv_init(sendbuf, BUFFER_SIZE, recvbuf, BUFFER_SIZE);
    kd_publish_devices();
    kdgInitialized = 1;
    set_imask(mask);
    return err;
}

Sint32 kdInitSystemEx(Sint32 *devmap, void **recvbuf, void *sendbuf, Sint32 num)
{
    Uint32 mask = get_imask();
    Sint32 err;

    set_imask(IMASK_ALL);
    _mp_SemaphoreAddress = (char *)((Uint32)_mp_SemaphoreAddress | P2);
    kd_setup();
    err = mpdrv_init_ex(devmap, recvbuf, sendbuf, num);
    kd_publish_devices();
    kdgInitialized = 1;
    set_imask(mask);
    return err;
}

Sint32 kdSendFrame(void)
{
    Sint32 err;

    if (kdgInitialized == 0) {
        return 0;
    }
    kdgGunLatchedPort = kdgGunReqPort - 1;
    kdgGunReqPort = 0;
    if (kdgGunReadPort != 0) {
        kdgGunPosition[0] = GUN_POSITION & FIELD_BITS;
        kdgGunPosition[1] = (Sint16)(GUN_POSITION >> GUN_Y_SHIFT) & FIELD_BITS;
    }
    kdgGunReadPort = 0;
    if (kdgFlashFlag != 0) {
        BORDER_COLOR = kdgBorder;
        VIDEO_CONTROL &= ~VIDEO_BLANK;
        kdgFlashFlag = 0;
    }
    if (INT_ERROR_STATUS & INT_MAPLE_ERRORS) {
        if (INT_ERROR_STATUS & INT_MAPLE_ERROR(0)) {
            kdgSystemInfo.error_count[0]++;
            if (kdgErrFunc != NULL) {
                kdgErrFunc(KD_IN_SEND, KD_ERR_BUS(0), kdgSystemInfo.vbin_count,
                           INT_ERROR_STATUS);
            }
        }
        if (INT_ERROR_STATUS & INT_MAPLE_ERROR(1)) {
            kdgSystemInfo.error_count[1]++;
            if (kdgErrFunc != NULL) {
                kdgErrFunc(KD_IN_SEND, KD_ERR_BUS(1), kdgSystemInfo.vbin_count,
                           INT_ERROR_STATUS);
            }
        }
        if (INT_ERROR_STATUS & INT_MAPLE_ERROR(2)) {
            kdgSystemInfo.error_count[2]++;
            if (kdgErrFunc != NULL) {
                kdgErrFunc(KD_IN_SEND, KD_ERR_BUS(2), kdgSystemInfo.vbin_count,
                           INT_ERROR_STATUS);
            }
        }
        if (INT_ERROR_STATUS & INT_MAPLE_ERROR(3)) {
            kdgSystemInfo.error_count[3]++;
            if (kdgErrFunc != NULL) {
                kdgErrFunc(KD_IN_SEND, KD_ERR_BUS(3), kdgSystemInfo.vbin_count,
                           INT_ERROR_STATUS);
            }
        }
        INT_ERROR_STATUS = INT_MAPLE_ERRORS;
        kdRecvFrame();
        err = mpdrv_frame_send();
        if (err >= 0) {
            kd_publish_devices();
        } else if (kdgErrFunc != NULL) {
            kdgErrFunc(KD_IN_SEND, KD_ERR_SEND_AGAIN, kdgSystemInfo.vbin_count,
                       err);
        }
    } else {
        err = mpdrv_frame_send();
        if (err >= 0) {
            kdgDmaType = DMA_FRAME;
            kdgSystemInfo.vover_count[kdgSurface] = 0;
            kdgSystemInfo.send_line[kdgSurface] = SYNC_STATUS & FIELD_BITS;
            kd_publish_devices();
            kdgSystemInfo.send_count++;
        } else {
            kdRecvFrame();
            kdgSystemInfo.cannot_send_count++;
            if (kdgErrFunc != NULL) {
                kdgErrFunc(KD_IN_SEND, KD_ERR_SEND, kdgSystemInfo.vbin_count,
                           err);
            }
        }
    }
    return err;
}

/* 1 plus the first port in light gun mode whose trigger was just pulled, or 0
 * for none. the scan stops there, and the ports after it wait for the next
 * scan. at each port it reaches, kdgTriggerOld takes kdgTriggerNew's bit.
 * kdgTriggerNew then takes the trigger bit of the port's root device, if it
 * is a light gun. a gun that is newly connected or didn't answer with data
 * leaves kdgTriggerNew as it was */
static Sint32 kd_scan_triggers(void)
{
    Sint32 port;
    Uint8 trigger;
    Uint8 changed;
    Uint8 ports;
    const KDS_DEVICE *dev;
    const KDS_DEVICEINFO *info;
    const Uint8 *response;

    ports = _mp->active_gunmode;
    for (port = 0; port < MPDRV_PORTS; port++) {
        if (!(ports & (1 << port))) {
            continue;
        }
        dev = kdGetDevice(kd_root_devices[port]);
        info = kdGetDeviceInfo(kd_root_devices[port]);
        kdgTriggerOld[port] = kdgTriggerNew[port];
        if ((info->function & KDD_FUNC_LIGHTGUN) && !dev->connect &&
            dev->response == KDD_RES_DATATRANSFER) {
            response = dev->recvdata;
            response += KD_CONDITION_AT;
            trigger = *response & GUN_TRIGGER;
            kdgTriggerNew[port] = trigger;
            changed = kdgTriggerOld[port] ^ trigger;
            if (!trigger && changed) {
                return port + 1;
            }
        }
    }
    return 0;
}

Sint32 kdRecvFrame(void)
{
    Uint32 mask = get_imask();
    Sint32 err;
    Sint32 i;
    struct kd_callback *callback;
    KD_CALLBACK func;

    set_imask(IMASK_ALL);
    err = mpdrv_frame_recv_pre();
    if (err == MPDRV_SEMAPHORE_TAKEN) {
        _mp->recv_pending = 1;
    } else if (err >= 0) {
        mpdrv_frame_recv_main();
        kdgSystemInfo.recv_line[kdgSurface] =
            (SYNC_STATUS & FIELD_BITS) +
            (kdgSystemInfo.vover_count[kdgSurface] *
             (SYNC_VBLANK & FIELD_BITS));
        kd_publish_devices();
        mpdrv_frame_recv_post();
        if (mpdrv_get_gunmode()) {
            if (kdgGunCallback != NULL) {
                if (kdgGunCallback()) {
                    kdgGunReadPort = kd_scan_triggers();
                }
            } else {
                kdgGunReadPort = kd_scan_triggers();
            }
            if (_mp->autoflash != 0) {
                if (kdgGunReadPort != 0) {
                    kdgBorder = BORDER_COLOR;
                    BORDER_COLOR = _mp->autoflash;
                    VIDEO_CONTROL |= VIDEO_BLANK;
                    kdgFlashFlag = 1;
                    kdgGunFlashCount++;
                }
            }
        }
        callback = kdgCbTbl;
        for (i = 0; i < DEVICE_SLOTS * KDD_DEV_MAX; i++, callback++) {
            if (callback->func != NULL &&
                kdGetStatus(callback->device, callback->seqno)) {
                func = callback->func;
                callback->func = NULL;
                func(callback->device, callback->seqno,
                     (KDS_DEVICE *)kdGetDevice(callback->device),
                     (KDS_DEVICEINFO *)kdGetDeviceInfo(callback->device));
            }
        }
        _mp->recv_pending = 0;
        kdgSurface ^= 1;
        kdgSystemInfo.recv_count++;
    } else if (kdgErrFunc != NULL) {
        kdgErrFunc(KD_IN_RECV, KD_ERR_RECV, kdgSystemInfo.vbin_count, err);
    }
    set_imask(mask);
    return err;
}

void kdExitSystem(void)
{
    Uint32 mask = get_imask();

    set_imask(IMASK_ALL);
    INT_LEVEL4_MASK &= ~(INT_MAPLE_DMA_END | INT_MAPLE_VBLANK_OVER);
    syChainDeleteHandler(kdgChID[3]);
    /* @bug the original deletes kdgChID[CHAINS], which lies past the array,
     * and never kdgChID[0]. so kdVbInHandler stays chained to the vertical
     * blank. a later kdInitSystem or kdInitSystemEx chains it a second time.
     * the GCC port deletes kdgChID[0] */
#ifdef NONMATCHING
    syChainDeleteHandler(kdgChID[0]);
#else
    syChainDeleteHandler(
        kdgChID[CHAINS]); /* NOLINT(clang-diagnostic-array-bounds) */
#endif
    syChainDeleteHandler(kdgChID[2]);
    syChainDeleteHandler(kdgChID[1]);
    mpdrv_exit();
    memset(kdgDevice, 0, sizeof(kdgDevice));
    set_imask(mask);
}

const KDS_DEVICE *kdGetDevice(Sint32 device)
{
    return &kdgDevice[device];
}

const KDS_DEVICEINFO *kdGetDeviceInfo(Sint32 device)
{
    const KDS_DEVICEINFO *info = mpdrv_get_deviceinfo(device);

    return info;
}

const KDS_PORT *kdGetPortStatus(Sint32 port)
{
    const KDS_PORT *status = mpdrv_get_portstatus(port);

    return status;
}

Sint32 kdGetStatus(Sint32 device, Sint32 seqno)
{
    return mpdrv_stat(device, seqno);
}

Sint32 kdSetDeviceRequest(Sint32 device)
{
    Sint32 seqno = mpdrv_set_dreq(device);

    if (_mp->recv_pending) {
        kdRecvFrame();
    }
    return seqno;
}

Sint32 kdSetAllStatusRequest(Sint32 device)
{
    Sint32 seqno = mpdrv_set_allstatreq(device);

    if (_mp->recv_pending) {
        kdRecvFrame();
    }
    return seqno;
}

Sint32 kdSetDeviceReset(Sint32 device)
{
    Sint32 seqno = mpdrv_set_dreset(device);

    if (_mp->recv_pending) {
        kdRecvFrame();
    }
    return seqno;
}

Sint32 kdSetDeviceKill(Sint32 device)
{
    Sint32 seqno = mpdrv_set_dkill(device);

    if (_mp->recv_pending) {
        kdRecvFrame();
    }
    return seqno;
}

Sint32 kdSetGetCondition(Sint32 device, Sint32 func)
{
    Sint32 seqno = mpdrv_set_getcond(device, func);

    if (_mp->recv_pending) {
        kdRecvFrame();
    }
    return seqno;
}

Sint32 kdSetGetMediaInfo(Sint32 device, Sint32 func, Sint32 pt)
{
    Sint32 seqno = mpdrv_set_getminfo(device, func, pt);

    if (_mp->recv_pending) {
        kdRecvFrame();
    }
    return seqno;
}

Sint32 kdSetBlockRead(Sint32 device, Sint32 func, Sint32 pt, Sint32 phase,
                      Sint32 block)
{
    Sint32 seqno = mpdrv_set_bread(device, func, pt, phase, block);

    if (_mp->recv_pending) {
        kdRecvFrame();
    }
    return seqno;
}

Sint32 kdSetBlockWrite(Sint32 device, Sint32 func, Sint32 pt, Sint32 phase,
                       Sint32 block, const void *src, Sint32 size)
{
    Sint32 seqno = mpdrv_set_bwrite(device, func, pt, phase, block, src, size);

    if (_mp->recv_pending) {
        kdRecvFrame();
    }
    return seqno;
}

Sint32 kdSetGetLastError(Sint32 device, Sint32 func, Sint32 pt, Sint32 phase,
                         Sint32 block)
{
    Sint32 seqno = mpdrv_set_getlerr(device, func, pt, phase, block);

    if (_mp->recv_pending) {
        kdRecvFrame();
    }
    return seqno;
}

Sint32 kdSetARControl(Sint32 device, const void *buf)
{
    Sint32 seqno = mpdrv_set_arctrl(device, buf);

    if (_mp->recv_pending) {
        kdRecvFrame();
    }
    return seqno;
}

Sint32 kdSetFT4Control(Sint32 device, const void *buf)
{
    Sint32 seqno = mpdrv_set_ft4ctrl(device, buf);

    if (_mp->recv_pending) {
        kdRecvFrame();
    }
    return seqno;
}

Sint32 kdSetSetCondition(Sint32 device, Sint32 func, const void *buf,
                         Sint32 size)
{
    Sint32 seqno = mpdrv_set_setcond(device, func, buf, size);

    if (_mp->recv_pending) {
        kdRecvFrame();
    }
    return seqno;
}

Sint32 kdSetTransmitAgain(Sint32 device)
{
    Sint32 seqno = mpdrv_set_transagain(device);

    if (_mp->recv_pending) {
        kdRecvFrame();
    }
    return seqno;
}

Sint32 kdSetResetPattern(Sint32 port)
{
    Sint32 seqno = mpdrv_set_hreset(port);

    if (_mp->recv_pending) {
        kdRecvFrame();
    }
    return seqno;
}

void kdGetVersion(Sint32 *major, Sint32 *minor)
{
    mpdrv_get_version(major, minor);
}

Sint32 kdIsChanged(Sint32 device)
{
    return mpdrv_ischanged(device);
}

void kdRecognizeChanged(Sint32 device)
{
    mpdrv_recognize(device);
}

const Uint8 *kdDevGetFD(const KDS_DEVICEINFO *dev, Uint32 func)
{
    Sint32 word = 0;
    Uint32 bit;
    Sint32 i;
    const Uint8 *fd = dev->fd[0];
    Uint32 function = dev->function;

    for (i = 0, bit = 0x80000000; i < 32; i++, bit >>= 1) {
        if (function & bit) {
            if (func == bit) {
                return fd;
            }
            word++;
            fd = dev->fd[word];
        }
    }
    return NULL;
}

Sint32 kdDevGetControllerInfo(KDS_CONTROLLERINFO *sinfo,
                              const KDS_DEVICEINFO *info)
{
    const Uint8 *fd = kdDevGetFD(info, KDD_FUNC_CONTROLLER);

    if (fd == NULL) {
        return -1;
    }
    sinfo->button = ((Uint32)fd[0] << 24) | ((Uint32)fd[1] << 16) |
                    ((Uint32)fd[2] << 8) | fd[3];
    return 0;
}

Sint32 kdDevGetStorageInfo(KDS_STORAGEINFO *sinfo, const KDS_DEVICEINFO *info)
{
    const Uint8 *fd = kdDevGetFD(info, KDD_FUNC_STORAGE);

    if (fd == NULL) {
        return -1;
    }
    sinfo->partition = fd[0] + 1;
    sinfo->blocksize = (fd[1] + 1) * BLOCK_UNIT;
    sinfo->writecount = (fd[2] >> 4) & 15;
    sinfo->readcount = fd[2] & 15;
    sinfo->removal = (fd[3] >> 7) & 1;
    return 0;
}

Sint32 kdDevGetSIPInfo(KDS_SIPINFO *sinfo, const KDS_DEVICEINFO *info)
{
    const Uint8 *fd = kdDevGetFD(info, KDD_FUNC_SOUNDINPUT);

    if (fd == NULL) {
        return -1;
    }
    sinfo->function = ((Uint32)fd[0] << 24) | ((Uint32)fd[1] << 16) |
                      ((Uint32)fd[2] << 8) | fd[3];
    return 0;
}

Sint32 kdDevGetLCDInfo(KDS_LCDINFO *sinfo, const KDS_DEVICEINFO *info)
{
    const Uint8 *fd = kdDevGetFD(info, KDD_FUNC_LCD);

    if (fd == NULL) {
        return -1;
    }
    sinfo->partition = fd[0] + 1;
    sinfo->blocksize = (fd[1] + 1) * BLOCK_UNIT;
    sinfo->writecount = (fd[2] >> 4) & 15;
    sinfo->direction = (fd[3] >> 6) & 3;
    sinfo->normally = (fd[3] >> 5) & 1;
    return 0;
}

Sint32 kdDevGetTimerInfo(KDS_TIMERINFO *sinfo, const KDS_DEVICEINFO *info)
{
    const Uint8 *fd = kdDevGetFD(info, KDD_FUNC_TIMER);

    if (fd == NULL) {
        return -1;
    }
    sinfo->write_timer = fd[0];
    sinfo->read_timer = fd[1];
    sinfo->button = fd[2];
    sinfo->alarm = fd[3];
    return 0;
}

Sint32 kdDevGetGunInfo(KDS_GUNINFO *sinfo, const KDS_DEVICEINFO *info)
{
    const Uint8 *fd = kdDevGetFD(info, KDD_FUNC_ARGUN);

    if (fd == NULL) {
        return -1;
    }
    sinfo->button = ((Uint32)fd[0] << 24) | ((Uint32)fd[1] << 16) |
                    ((Uint32)fd[2] << 8) | fd[3];
    return 0;
}

Sint32 kdDevGetVibrationInfo(KDS_VIBRATIONINFO *sinfo,
                             const KDS_DEVICEINFO *info)
{
    const Uint8 *fd = kdDevGetFD(info, KDD_FUNC_VIBRATION);

    if (fd == NULL) {
        return -1;
    }
    sinfo->vn = fd[0];
    sinfo->se = fd[1];
    return 0;
}

Sint32 kdSetDriverMode(Sint32 type, Sint32 mode)
{
    switch (type) {
    case KDD_MODE_NOPCOUNT:
        mpdrv_nopcount(mode);
        break;
    case KDD_MODE_TIMEOUT:
        mpdrv_timeout(mode);
        break;
    case KDD_MODE_DREQCOUNT:
        mpdrv_dreqcount(mode);
        break;
    case KDD_MODE_SPEED:
        mpdrv_speed(mode);
        break;
    case KDD_MODE_DEBUG:
        mpdrv_debugmode(mode);
        break;
    case KDD_MODE_DEVENDIAN:
        mpdrv_swapmode(mode);
        break;
    case KDD_MODE_OPTIMIZE:
        mpdrv_optimize(mode);
        break;
    case KDD_MODE_ROOTPLAY:
        mpdrv_rootplay(mode);
        break;
    case KDD_MODE_GUNMODE:
        mpdrv_gunmode(mode);
        break;
    case KDD_MODE_AUTOFLASH:
        mpdrv_autoflash(mode);
        break;
    default:
        return -1;
    }
    return 0;
}

Sint32 kdGetDriverMode(Sint32 type)
{
    switch (type) {
    case KDD_MODE_NOPCOUNT:
        return mpdrv_get_nopcount();
    case KDD_MODE_TIMEOUT:
        return mpdrv_get_timeout();
    case KDD_MODE_DREQCOUNT:
        return mpdrv_get_dreqcount();
    case KDD_MODE_SPEED:
        return mpdrv_get_speed();
    case KDD_MODE_DEBUG:
        return mpdrv_get_debugmode();
    case KDD_MODE_DEVENDIAN:
        return mpdrv_get_swapmode();
    case KDD_MODE_OPTIMIZE:
        return mpdrv_get_optimize();
    case KDD_MODE_ROOTPLAY:
        return mpdrv_get_rootplay();
    case KDD_MODE_GUNMODE:
        return mpdrv_get_gunmode();
    case KDD_MODE_AUTOFLASH:
        return mpdrv_get_autoflash();
    default:
        return -1;
    }
}

const KDS_SYSTEMINFO *kdGetSystemInfo(void)
{
    return &kdgSystemInfo;
}

void kdGetGunPosition(Sint32 *x, Sint32 *y)
{
    *x = kdgGunPosition[0];
    *y = kdgGunPosition[1];
}

Sint32 kdGetGunLatchedPort(void)
{
    return kdgGunLatchedPort;
}

void kdSetGunTrigger(Uint32 port)
{
    kdgGunReadPort = port + 1;
}

void kdSetGunCallback(Sint32 (*func)(void))
{
    kdgGunCallback = func;
}

void kdSetHandler(Uint32 no, void (*handler)(void))
{
    if (no <= HANDLERS - 1) {
        kdgHandler[no] = handler;
    }
}

Sint32 kdSetCallback(Sint32 device, KD_CALLBACK func, Sint32 seqno)
{
    struct kd_callback *callback =
        &kdgCbTbl[(device * DEVICE_SLOTS) + _mp->received];

    callback->func = func;
    callback->seqno = seqno;
    callback->device = device;
    return 0;
}

Sint32 kdSetDeviceRequestEx(Sint32 device, KD_CALLBACK cbfunc)
{
    Sint32 seqno;

    if (!tas(_mp_SemaphoreAddress)) {
        mpdrv_dpf(kd_no_semaphore);
        return MPDRV_SEMAPHORE_TAKEN;
    }
    seqno = mpdrv_set_dreq_ns(device);
    if (seqno > 0) {
        kdSetCallback(device, cbfunc, seqno);
    }
    *_mp_SemaphoreAddress = 0;
    if (_mp->recv_pending) {
        kdRecvFrame();
    }
    return seqno;
}

Sint32 kdSetAllStatusRequestEx(Sint32 device, KD_CALLBACK cbfunc)
{
    Sint32 seqno;

    if (!tas(_mp_SemaphoreAddress)) {
        mpdrv_dpf(kd_no_semaphore);
        return MPDRV_SEMAPHORE_TAKEN;
    }
    seqno = mpdrv_set_allstatreq_ns(device);
    if (seqno > 0) {
        kdSetCallback(device, cbfunc, seqno);
    }
    *_mp_SemaphoreAddress = 0;
    if (_mp->recv_pending) {
        kdRecvFrame();
    }
    return seqno;
}

Sint32 kdSetDeviceResetEx(Sint32 device, KD_CALLBACK cbfunc)
{
    Sint32 seqno;

    if (!tas(_mp_SemaphoreAddress)) {
        mpdrv_dpf(kd_no_semaphore);
        return MPDRV_SEMAPHORE_TAKEN;
    }
    seqno = mpdrv_set_dreset_ns(device);
    if (seqno > 0) {
        kdSetCallback(device, cbfunc, seqno);
    }
    *_mp_SemaphoreAddress = 0;
    if (_mp->recv_pending) {
        kdRecvFrame();
    }
    return seqno;
}

Sint32 kdSetDeviceKillEx(Sint32 device, KD_CALLBACK cbfunc)
{
    Sint32 seqno;

    if (!tas(_mp_SemaphoreAddress)) {
        mpdrv_dpf(kd_no_semaphore);
        return MPDRV_SEMAPHORE_TAKEN;
    }
    seqno = mpdrv_set_dkill_ns(device);
    if (seqno > 0) {
        kdSetCallback(device, cbfunc, seqno);
    }
    *_mp_SemaphoreAddress = 0;
    if (_mp->recv_pending) {
        kdRecvFrame();
    }
    return seqno;
}

Sint32 kdSetGetConditionEx(Sint32 device, Sint32 func, KD_CALLBACK cbfunc)
{
    Sint32 seqno;

    if (!tas(_mp_SemaphoreAddress)) {
        mpdrv_dpf(kd_no_semaphore);
        return MPDRV_SEMAPHORE_TAKEN;
    }
    seqno = mpdrv_set_getcond_ns(device, func);
    if (seqno > 0) {
        kdSetCallback(device, cbfunc, seqno);
    }
    *_mp_SemaphoreAddress = 0;
    if (_mp->recv_pending) {
        kdRecvFrame();
    }
    return seqno;
}

Sint32 kdSetGetMediaInfoEx(Sint32 device, Sint32 func, Sint32 pt,
                           KD_CALLBACK cbfunc)
{
    Sint32 seqno;

    if (!tas(_mp_SemaphoreAddress)) {
        mpdrv_dpf(kd_no_semaphore);
        return MPDRV_SEMAPHORE_TAKEN;
    }
    seqno = mpdrv_set_getminfo_ns(device, func, pt);
    if (seqno > 0) {
        kdSetCallback(device, cbfunc, seqno);
    }
    *_mp_SemaphoreAddress = 0;
    if (_mp->recv_pending) {
        kdRecvFrame();
    }
    return seqno;
}

Sint32 kdSetBlockReadEx(Sint32 device, Sint32 func, Sint32 pt, Sint32 phase,
                        Sint32 block, KD_CALLBACK cbfunc)
{
    Sint32 seqno;

    if (!tas(_mp_SemaphoreAddress)) {
        mpdrv_dpf(kd_no_semaphore);
        return MPDRV_SEMAPHORE_TAKEN;
    }
    seqno = mpdrv_set_bread_ns(device, func, pt, phase, block);
    if (seqno > 0) {
        kdSetCallback(device, cbfunc, seqno);
    }
    *_mp_SemaphoreAddress = 0;
    if (_mp->recv_pending) {
        kdRecvFrame();
    }
    return seqno;
}

Sint32 kdSetBlockWriteEx(Sint32 device, Sint32 func, Sint32 pt, Sint32 phase,
                         Sint32 block, const void *src, Sint32 size,
                         KD_CALLBACK cbfunc)
{
    Sint32 seqno;

    if (!tas(_mp_SemaphoreAddress)) {
        mpdrv_dpf(kd_no_semaphore);
        return MPDRV_SEMAPHORE_TAKEN;
    }
    seqno = mpdrv_set_bwrite_ns(device, func, pt, phase, block, src, size);
    if (seqno > 0) {
        kdSetCallback(device, cbfunc, seqno);
    }
    *_mp_SemaphoreAddress = 0;
    if (_mp->recv_pending) {
        kdRecvFrame();
    }
    return seqno;
}

Sint32 kdSetGetLastErrorEx(Sint32 device, Sint32 func, Sint32 pt, Sint32 phase,
                           Sint32 block, KD_CALLBACK cbfunc)
{
    Sint32 seqno;

    if (!tas(_mp_SemaphoreAddress)) {
        mpdrv_dpf(kd_no_semaphore);
        return MPDRV_SEMAPHORE_TAKEN;
    }
    seqno = mpdrv_set_getlerr_ns(device, func, pt, phase, block);
    if (seqno > 0) {
        kdSetCallback(device, cbfunc, seqno);
    }
    *_mp_SemaphoreAddress = 0;
    if (_mp->recv_pending) {
        kdRecvFrame();
    }
    return seqno;
}

Sint32 kdSetARControlEx(Sint32 device, const void *buf, KD_CALLBACK cbfunc)
{
    Sint32 seqno;

    if (!tas(_mp_SemaphoreAddress)) {
        mpdrv_dpf(kd_no_semaphore);
        return MPDRV_SEMAPHORE_TAKEN;
    }
    seqno = mpdrv_set_arctrl_ns(device, buf);
    if (seqno > 0) {
        kdSetCallback(device, cbfunc, seqno);
    }
    *_mp_SemaphoreAddress = 0;
    if (_mp->recv_pending) {
        kdRecvFrame();
    }
    return seqno;
}

Sint32 kdSetFT4ControlEx(Sint32 device, const void *buf, KD_CALLBACK cbfunc)
{
    Sint32 seqno;

    if (!tas(_mp_SemaphoreAddress)) {
        mpdrv_dpf(kd_no_semaphore);
        return MPDRV_SEMAPHORE_TAKEN;
    }
    seqno = mpdrv_set_ft4ctrl_ns(device, buf);
    if (seqno > 0) {
        kdSetCallback(device, cbfunc, seqno);
    }
    *_mp_SemaphoreAddress = 0;
    if (_mp->recv_pending) {
        kdRecvFrame();
    }
    return seqno;
}

Sint32 kdSetSetConditionEx(Sint32 device, Sint32 func, const void *buf,
                           Sint32 size, KD_CALLBACK cbfunc)
{
    Sint32 seqno;

    if (!tas(_mp_SemaphoreAddress)) {
        mpdrv_dpf(kd_no_semaphore);
        return MPDRV_SEMAPHORE_TAKEN;
    }
    seqno = mpdrv_set_setcond_ns(device, func, buf, size);
    if (seqno > 0) {
        kdSetCallback(device, cbfunc, seqno);
    }
    *_mp_SemaphoreAddress = 0;
    if (_mp->recv_pending) {
        kdRecvFrame();
    }
    return seqno;
}
