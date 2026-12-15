/* the peripheral server and the light gun calls. the server fills each
 * port's PDS_PERIPHERAL from Kaede's records of the port's device. the gun
 * calls wrap Kaede's */
#include <kaede.h>
#include <sg_xpt.h>
#include <shinobi.h>
#include <string.h>

/* each connector has six port numbers, its controller's first */
#define PORTS_PER_CONNECTOR 6
/* the bytes of a controller's condition: the buttons, low byte and then
 * high, then a byte each for r, l, x1, y1, x2 and y2 */
enum {
    BUTTONS_LOW,
    BUTTONS_HIGH,
    TRIGGER_R,
    TRIGGER_L,
    AXIS_X1,
    AXIS_Y1,
    AXIS_X2,
    AXIS_Y2
};
/* a button word with every button's bit set */
#define ALL_BUTTONS 0xffffffff
/* an axis is its byte less AXIS_CENTER, -128 to 127 */
#define AXIS_CENTER 128
/* pdgThOn and pdgThOff as pdInitPeripheral and pdInitPeripheralEx leave
 * them */
#define THRESHOLD_ON 192
#define THRESHOLD_OFF 160
/* PDD_MODE_TYPE_A's layout of a controller's support. TYPE_A_L is set for
 * PDD_DEV_SUPPORT_AL, and TYPE_A_R for PDD_DEV_SUPPORT_AR. TYPE_A_AXES holds
 * the bits from PDD_DEV_SUPPORT_AX1 up, moved down TYPE_A_AXES_SHIFT bits */
#define TYPE_A_L 0xf0
#define TYPE_A_R 0x0f
#define TYPE_A_AXES 0x3fff00
#define TYPE_A_AXES_SHIFT 10

/* the library exports these globals down to pdgThOff, which no header declares.
 * pad_no_device and pad_gun_ports alone are static */
/* NOLINTBEGIN(misc-use-internal-linkage) */
#ifndef PD_BUILD
#define PD_BUILD "Jul 30 1999 15:01:33"
#endif
const char pdgBuild[] = "\npd Ver 1.50 Build:" PD_BUILD "\n";
/* pdGunLeave clears this slot of Kaede's handlers. nothing puts a handler
 * in it */
const Uint32 pdgGunHandlerNo = 10;
/* pdExecPeripheralServer updates the ports only while this is set */
const Bool pdgAutoServer = TRUE;
static const char pad_no_device[] = "(no device)";
/* the controller port of each connector. kdGetGunLatchedPort's result
 * indexes it */
static const Sint32 pad_gun_ports[4] = {PDD_PORT_A0, PDD_PORT_B0, PDD_PORT_C0,
                                        PDD_PORT_D0};

/* pdInitPeripheral and pdInitPeripheralEx set this to TRUE. nothing reads
 * it */
Bool pdgEnableSupport;
/* whether the last init call started Kaede. pdExitPeripheral stops Kaede
 * while this is set, and leaves it set */
Bool pdgKaedeInitFlag;
/* the last nonzero portbit pdGunEnter took, or 0 after an init call or
 * pdGunLeave. nothing reads it */
Uint32 pdgGunMode;
PDS_PERIPHERAL pdgPeripheral[KDD_DEV_MAX];
/* each port's PDD_ERR_ code */
Sint32 pdgPerError[KDD_DEV_MAX];
/* the logic the last init call took. PDD_PLOGIC_ACTIVE is active logic, and
 * any other value negative logic */
Sint32 pdgLogic;
/* a trigger byte at or above pdgThOn presses TL or TR. one at or below
 * pdgThOff releases it. between the two, the button stays as it was */
Uint8 pdgThOn;
Uint8 pdgThOff;
/* NOLINTEND(misc-use-internal-linkage) */
/* whether each port's l and r triggers hold TL and TR pressed. a trigger
 * byte between the two thresholds reads these */
static Uint8 pad_l_pressed[KDD_DEV_MAX];
static Uint8 pad_r_pressed[KDD_DEV_MAX];

static void pad_clear(PDS_PERIPHERAL *per);

void pdInitPeripheral(Sint32 logic, void *recvbuf, void *sendbuf)
{
    Sint32 i;

    pdgLogic = logic;
    pdgKaedeInitFlag = FALSE;
    pdgEnableSupport = TRUE;
    pdgGunMode = 0;
    memset(pdgPeripheral, 0, sizeof(pdgPeripheral));
    if (sendbuf != NULL && recvbuf != NULL) {
        pdgKaedeInitFlag = TRUE;
        kdInitSystem(recvbuf, sendbuf);
    }
    for (i = 0; i < KDD_DEV_MAX; i++) {
        pdgPeripheral[i].info = (PDS_PERIPHERALINFO *)kdGetDeviceInfo(i);
        pad_clear(&pdgPeripheral[i]);
        pdgPerError[i] = PDD_ERR_OK;
        pad_l_pressed[i] = FALSE;
        pad_r_pressed[i] = FALSE;
    }
    pdgThOn = THRESHOLD_ON;
    pdgThOff = THRESHOLD_OFF;
}

void pdInitPeripheralEx(Sint32 logic, Sint32 *permap, void **recvbuf,
                        void *sendbuf, Sint32 num)
{
    Sint32 i;

    pdgLogic = logic;
    pdgKaedeInitFlag = FALSE;
    pdgEnableSupport = TRUE;
    pdgGunMode = 0;
    memset(pdgPeripheral, 0, sizeof(pdgPeripheral));
    if (sendbuf != NULL && recvbuf != NULL) {
        pdgKaedeInitFlag = TRUE;
        kdInitSystemEx(permap, recvbuf, sendbuf, num);
    }
    for (i = 0; i < KDD_DEV_MAX; i++) {
        pdgPeripheral[i].info = (PDS_PERIPHERALINFO *)kdGetDeviceInfo(i);
        pad_clear(&pdgPeripheral[i]);
        pdgPerError[i] = PDD_ERR_OK;
        pad_l_pressed[i] = FALSE;
        pad_r_pressed[i] = FALSE;
    }
    pdgThOn = THRESHOLD_ON;
    pdgThOff = THRESHOLD_OFF;
}

/* set per for a port with no device. on, off, press and release show every
 * button up and none changed, in pdgLogic's sense. info and old keep their
 * values */
static void pad_clear(PDS_PERIPHERAL *per)
{
    per->id = 0;
    per->support = 0;
    if (pdgLogic == PDD_PLOGIC_ACTIVE) {
        per->on = 0;
        per->off = ALL_BUTTONS;
        per->press = 0;
        per->release = 0;
    } else {
        per->on = ALL_BUTTONS;
        per->off = 0;
        per->press = ALL_BUTTONS;
        per->release = ALL_BUTTONS;
    }
    per->x1 = per->y1 = per->x2 = per->y2 = per->l = per->r = 0;
    per->extend = NULL;
    per->name = (char *)pad_no_device;
}

/* set per's on, triggers and axes from the condition in device's recvdata.
 * on takes pdgLogic's sense. a trigger or an axis that per->support lacks
 * reads 0. port is device's port, which indexes pad_l_pressed and
 * pad_r_pressed */
static void pad_read_controller(PDS_PERIPHERAL *per, const KDS_DEVICE *device,
                                Sint32 port)
{
    Uint32 on;
    Uint8 *data;

    data = device->recvdata;
    data = data + KD_CONDITION_AT;
    /* a pressed button's bit is clear in the condition. bits 16 to 31, which
     * the condition lacks, start set */
    on = data[BUTTONS_LOW] | data[BUTTONS_HIGH] << 8 | 0xffff0000;
    if (data[TRIGGER_L] >= pdgThOn) {
        on &= ~PDD_DGT_TL;
        pad_l_pressed[port] = TRUE;
    } else if (data[TRIGGER_L] <= pdgThOff) {
        on |= PDD_DGT_TL;
        pad_l_pressed[port] = FALSE;
    } else if (pad_l_pressed[port]) {
        on &= ~PDD_DGT_TL;
    }
    if (data[TRIGGER_R] >= pdgThOn) {
        on &= ~PDD_DGT_TR;
        pad_r_pressed[port] = TRUE;
    } else if (data[TRIGGER_R] <= pdgThOff) {
        on |= PDD_DGT_TR;
        pad_r_pressed[port] = FALSE;
    } else if (pad_r_pressed[port]) {
        on &= ~PDD_DGT_TR;
    }
    if (pdgLogic == PDD_PLOGIC_ACTIVE) {
        on ^= ALL_BUTTONS;
    }
    per->on = on;
    per->r = (per->support & PDD_DEV_SUPPORT_AR) ? data[TRIGGER_R] : 0;
    per->l = (per->support & PDD_DEV_SUPPORT_AL) ? data[TRIGGER_L] : 0;
    per->x1 =
        (per->support & PDD_DEV_SUPPORT_AX1) ? data[AXIS_X1] - AXIS_CENTER : 0;
    per->y1 =
        (per->support & PDD_DEV_SUPPORT_AY1) ? data[AXIS_Y1] - AXIS_CENTER : 0;
    per->x2 =
        (per->support & PDD_DEV_SUPPORT_AX2) ? data[AXIS_X2] - AXIS_CENTER : 0;
    per->y2 =
        (per->support & PDD_DEV_SUPPORT_AY2) ? data[AXIS_Y2] - AXIS_CENTER : 0;
}

/* return support in PDD_MODE_TYPE_A's layout, which has no button bits */
static Uint32 pad_type_a_support(Uint32 support)
{
    Uint32 type_a = (support >> TYPE_A_AXES_SHIFT) & TYPE_A_AXES;

    if (support & PDD_DEV_SUPPORT_AL) {
        type_a |= TYPE_A_L;
    }
    if (support & PDD_DEV_SUPPORT_AR) {
        type_a |= TYPE_A_R;
    }
    return type_a;
}

/* set per's support, id and name from info. support is the button word
 * kdDevGetControllerInfo gives, in PDD_MODE_TYPE_A's layout under that mode.
 * id is a copy of support. where kdDevGetControllerInfo fails, support and
 * id are 0, and name keeps its value */
static void pad_identify(PDS_PERIPHERAL *per, const KDS_DEVICEINFO *info)
{
    KDS_CONTROLLERINFO controller;

#ifdef NONMATCHING
    /* the GCC port sets controller.button for the device the @bug below
     * names */
    controller.button = 0;
#endif
    if (info->function & KDD_FUNC_CONTROLLER) {
        if (kdDevGetControllerInfo(&controller, info) < 0) {
            per->support = 0;
            per->id = 0;
            return;
        }
    }
    /* @bug for a device with KDD_FUNC_ARGUN and without KDD_FUNC_CONTROLLER,
     * controller.button is never set. support and id take whatever the stack
     * held */
    if (kdGetDriverMode(KDD_MODE_DEVENDIAN) == PDD_MODE_TYPE_A) {
        per->support = pad_type_a_support(controller.button);
    } else {
        per->support = controller.button;
    }
    per->id = per->support;
    per->name = (char *)info->product_name;
}

/* return the PDD_ERR_ code for device's response. per and info go unread */
static Sint32 pad_response_error(PDS_PERIPHERAL *per,
                                 const KDS_DEVICEINFO *info,
                                 const KDS_DEVICE *device)
{
    switch (device->response) {
    case KDD_RES_TRANSMITAGAIN:
        return (Sint32)PDD_ERR_RETRY;
    case KDD_RES_NORESPONSE:
    case KDD_RES_DATATRANSFER:
    case KDD_RES_DEVICESTATUS:
    case KDD_RES_DEVICEALLSTATUS:
    case 0:
        return PDD_ERR_OK;
    default:
        return (Sint32)PDD_ERR_GENERIC;
    }
}

void pdExecPeripheralServer(void)
{
    if (pdgAutoServer) {
        pdExecPeripheralServerUser();
    }
}

void pdExecPeripheralServerUser(void)
{
    Sint32 i;
    Sint32 count;
    const KDS_DEVICE *device;
    const KDS_DEVICEINFO *info;
    PDS_PERIPHERAL *per;
    Uint32 changed;

    for (i = 0, count = 0; i < KDD_DEV_MAX; i++, count++) {
        device = kdGetDevice(i);
        info = kdGetDeviceInfo(i);
        per = &pdgPeripheral[i];
        per->info = (PDS_PERIPHERALINFO *)info;
        per->old = per->on;
        pdgPerError[i] = pad_response_error(per, info, device);
        if (i % PORTS_PER_CONNECTOR == 0) {
            if ((info->function & (KDD_FUNC_CONTROLLER | KDD_FUNC_ARGUN)) &&
                device->connect == 0 &&
                device->response == KDD_RES_DATATRANSFER) {
                pad_identify(per, info);
                pad_read_controller(per, device, i);
            } else {
                pad_clear(per);
            }
            per->off = ~per->on;
            if (pdgLogic == PDD_PLOGIC_ACTIVE) {
                changed = per->old ^ per->on;
                per->press = per->on & changed;
                per->release = changed & per->off;
            } else {
                changed = per->old ^ per->on;
                changed ^= ALL_BUTTONS;
                per->press = per->on | changed;
                per->release = changed | per->off;
            }
        } else {
            per->name = (char *)info->product_name;
        }
    }
}

const PDS_PERIPHERAL *pdGetPeripheral(Uint32 port)
{
    return &pdgPeripheral[port];
}

void pdExitPeripheral(void)
{
    Sint32 i;

    if (pdgKaedeInitFlag) {
        kdExitSystem();
    }
    memset(pdgPeripheral, 0, sizeof(pdgPeripheral));
    for (i = 0; i < KDD_DEV_MAX; i++) {
        pad_clear(&pdgPeripheral[i]);
        pdgPerError[i] = PDD_ERR_OK;
    }
}

Sint32 pdGetPeripheralError(Uint32 port)
{
    return pdgPerError[port];
}

const PDS_PERIPHERALINFO *pdGetPeripheralInfo(Uint32 port)
{
    return (const PDS_PERIPHERALINFO *)kdGetDeviceInfo(port);
}

void pdSetMode(Sint32 mode)
{
    kdSetDriverMode(KDD_MODE_DEVENDIAN, mode);
}

Sint32 pdGetMode(void)
{
    return kdGetDriverMode(KDD_MODE_DEVENDIAN);
}

void pdSetOptimize(Uint32 count)
{
    kdSetDriverMode(KDD_MODE_OPTIMIZE, count);
}

Uint32 pdGetOptimize(void)
{
    return kdGetDriverMode(KDD_MODE_OPTIMIZE);
}

void pdSetThreshold(Uint8 on, Uint8 off)
{
    pdgThOn = on;
    pdgThOff = off;
}

void pdGunEnter(Uint32 portbit)
{
    if (portbit) {
        kdSetDriverMode(KDD_MODE_GUNMODE, portbit);
        kdSetDriverMode(KDD_MODE_AUTOFLASH, -1);
        pdgGunMode = portbit;
    }
}

void pdGunLeave(void)
{
    kdSetDriverMode(KDD_MODE_GUNMODE, 0);
    kdSetDriverMode(KDD_MODE_AUTOFLASH, 0);
    kdSetHandler(pdgGunHandlerNo, NULL);
    pdgGunMode = 0;
}

Sint32 pdGunCheck(void)
{
    return kdGetDriverMode(KDD_MODE_GUNMODE);
}

void pdGunGetPosition(Sint32 *x, Sint32 *y)
{
    kdGetGunPosition(x, y);
}

void pdGunSetFlashColor(Uint32 color)
{
    kdSetDriverMode(KDD_MODE_AUTOFLASH, color);
}

Uint32 pdGunGetFlashColor(void)
{
    return kdGetDriverMode(KDD_MODE_AUTOFLASH);
}

Sint32 pdGunGetLatchedPort(void)
{
    Sint32 port = kdGetGunLatchedPort();

    if (port > 0) {
        port = pad_gun_ports[port];
    }
    return port;
}

void pdGunSetTrigger(Uint32 port)
{
    switch (port) {
    case PDD_PORT_A0:
        kdSetGunTrigger(0);
        break;
    case PDD_PORT_B0:
        kdSetGunTrigger(1);
        break;
    case PDD_PORT_C0:
        kdSetGunTrigger(2);
        break;
    case PDD_PORT_D0:
        kdSetGunTrigger(3);
        break;
    }
}

void pdGunSetCallback(Sint32 (*func)(void))
{
    kdSetGunCallback(func);
}
