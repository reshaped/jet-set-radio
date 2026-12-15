/* the keyboard library's interface. nothing defines a function declared
 * here, and nothing includes the header */
#ifndef SG_PDKBD_H
#define SG_PDKBD_H

#include <sg_xpt.h>

typedef struct {
    Uint8 lang;
    Uint8 type;
    Uint8 led;
    Uint8 led_ctrl;
} PDS_KEYBOARDINFO;

typedef struct {
    Uint8 ctrl;
    Uint8 led;
    Uint8 key[6];
    PDS_KEYBOARDINFO *info;
} PDS_KEYBOARD;

void pdKbdInit(void);
void pdKbdExit(void);
const PDS_KEYBOARD *pdKbdGetData(Uint32 port);
const PDS_KEYBOARDINFO *pdKbdGetInfo(Uint32 port);
void pdKbdExecServer(void);

#endif
