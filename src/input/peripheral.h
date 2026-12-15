#ifndef JGR_PERIPHERAL_H
#define JGR_PERIPHERAL_H

#include "input/input.h"

/* MAPLE_ACTIVE_LOGIC is the SDK's PDD_PLOGIC_ACTIVE, under which a pressed
 * button's bit is set. MAPLE_DEVICES_PER_PORT counts a port's controller and
 * the two devices in its expansion sockets */
enum {
    MAPLE_ACTIVE_LOGIC = 0,
    MAPLE_DEVICES_PER_PORT = 3,
    MAPLE_DEVICES = INPUT_PAD_COUNT * MAPLE_DEVICES_PER_PORT
};
/* each port's controller, by Maple device number: the SDK's PDD_PORT_A0 to
 * PDD_PORT_D0. a port's two expansion sockets take the next two numbers */
enum {
    CONTROLLER_A = 0,
    CONTROLLER_B = 6,
    CONTROLLER_C = 12,
    CONTROLLER_D = 18
};

/* the map and buffers init_peripherals gives pdInitPeripheralEx. the
 * selector, which has no init_peripherals, passes them from sbInitSystem */
extern int device_map[MAPLE_DEVICES];
extern void *device_buffers[MAPLE_DEVICES];
extern unsigned char send_buffer[];

/* the SDK's PDS_PERIPHERAL: a device's state at the latest
 * pdExecPeripheralServer update */
typedef struct {
    unsigned id, support, on, off, press, release;
    unsigned short r, l;
    short x1, y1, x2, y2;
    char *name;
    void *extend;
    unsigned old;
    void *info;
} Peripheral;

/* start the Maple driver on the count devices whose numbers map lists.
 * recv[i] is device map[i]'s buffer, which takes two 1 KiB responses. send
 * takes two outgoing frames, each count KiB. the driver first rounds each
 * buffer's address up to a multiple of 32 */
void pdInitPeripheralEx(int logic, int *map, void **recv, void *send,
                        int count);

/* update the record of each port's controller from the Maple driver's latest
 * responses. press and release then hold the buttons that went down and up
 * since the update before */
void pdExecPeripheralServer(void);

/* device's record. where no controller answers, the record has no buttons
 * down and every axis and trigger at 0 */
const Peripheral *pdGetPeripheral(unsigned device);

#endif
