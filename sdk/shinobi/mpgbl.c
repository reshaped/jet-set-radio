#include <maple_driver.h>

/* the Maple addresses of a port's six devices, in device number order. the
 * root device's comes first. the five expansion devices' addresses follow,
 * each with its socket's bit set, from bit 0 up. port_bits is the port's
 * number as an address holds it, in its top two bits */
#define PORT_ADDRESSES(port_bits)                                              \
    (port_bits) | MPDRV_ADDRESS_ROOT, (port_bits) | 1, (port_bits) | 2,        \
        (port_bits) | 4, (port_bits) | 8, (port_bits) | 16

const Uint8 _mp_Per2APTable[KDD_DEV_MAX] = {
    PORT_ADDRESSES(0x00),
    PORT_ADDRESSES(0x40),
    PORT_ADDRESSES(0x80),
    PORT_ADDRESSES(0xc0),
};

const Sint32 _mp_RootDeviceNo[MPDRV_PORTS] = {
    0,
    MPDRV_PORT_DEVICES,
    2 * MPDRV_PORT_DEVICES,
    3 * MPDRV_PORT_DEVICES,
};

const Sint32 _mp_MajorVersion = 1;
const Sint32 _mp_MinorVersion = 3;

struct mp_context _mp_Context;
struct mp_context *_mp;
