/* the LCD of a VMU: its orientations and its image writes. port is the
 * VMU's device number, a PDD_PORT_ value */
#ifndef SG_LCD_H
#define SG_LCD_H
#include <sg_xpt.h>

/* what a write returns. PDD_LCDERR_BUSY means Kaede couldn't queue the
 * write. PDD_LCDERR_NO_LCD means pdVmsLcdIsReady refused the port */
#define PDD_LCDERR_OK 0
#define PDD_LCDERR_BUSY (-1)
#define PDD_LCDERR_NO_LCD (-2)

#define PDD_LCD_DIRECTION_NORMAL 0
#define PDD_LCD_DIRECTION_FLIP 1
#define PDD_LCD_DIRECTION_LEFT 2
#define PDD_LCD_DIRECTION_RIGHT 3

/* pdVmsLcdWrite's flags: mirror the image, turn it upside down, or both. any
 * other flag leaves the image as it is */
#define PDD_LCD_FLAG_HFLIP 1
#define PDD_LCD_FLAG_VFLIP 2
#define PDD_LCD_FLAG_HVFLIP 3

/* nothing defines pdLcdInit, pdLcdExit or pdLcdGetDirection */
void pdLcdInit(void);
void pdLcdExit(void);
Sint32 pdLcdGetDirection(Uint32 port);
/* each port's LCD number, or 255 for a port that has none. the first two
 * expansion sockets of each controller have 0 to 7, in port order */
extern const Uint8 pdgLcdNo[24];

/* pdVmsLcdWrite takes an image of 48 by 32 pixels at data, a byte each. it
 * packs the image into a copy of a bit each, flipped as flag says. a pixel
 * is set where its byte has bit 3 set. it writes the copy to port's LCD.
 * pdVmsLcdWrite1 writes data itself, 192 bytes already packed. each returns
 * a PDD_LCDERR_ code */
Sint32 pdVmsLcdWrite(Uint32 port, void *data, Uint32 flag);
Sint32 pdVmsLcdWrite1(Uint32 port, void *data);
/* 1 when port holds a VMU whose LCD these calls can write, and 0 otherwise.
 * such a device has the storage, LCD and timer functions and no other. its
 * LCD has one partition, and takes a block of 192 bytes in one write. the
 * LCD's direction is KDD_LCD_HV_00, and it is KDD_LCD_NORMALLYWHITE */
Sint32 pdVmsLcdIsReady(Uint32 port);

#endif
