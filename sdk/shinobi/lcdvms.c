/* the VMU LCD calls of sg_lcd.h. two write an image to a VMU's LCD, and
 * pdVmsLcdIsReady tests for an LCD they can write */
#include <kaede.h>
#include <sg_lcd.h>
#include <sg_xpt.h>
#include <shinobi.h>

/* the count of LCDs pdgLcdNo numbers. lcd.h's table gives each of the four
 * controllers two, in its first two expansion sockets */
#define LCDS 8
/* an LCD image is LCD_WIDTH by LCD_HEIGHT pixels at a bit each, LCD_SIZE
 * bytes. kdSetBlockWrite takes that size in 4-byte words, LCD_WORDS */
#define LCD_WIDTH 48
#define LCD_HEIGHT 32
#define LCD_SIZE (LCD_WIDTH * LCD_HEIGHT / 8)
#define LCD_WORDS (LCD_SIZE / 4)
/* pdVmsLcdIsReady takes a device for a VMU only where its function bits are
 * exactly these */
#define VMS_TYPE (PDD_DEVTYPE_STORAGE | PDD_DEVTYPE_LCD | PDD_DEVTYPE_TIMER)
/* pdVmsLcdIsReady requires an LCD's partition to be LCD_PARTITION. its block
 * must take LCD_WRITES write, the one kdSetBlockWrite makes */
#define LCD_PARTITION 1
#define LCD_WRITES 1

/* lcdasm.src's routines. each packs the LCD_WIDTH by LCD_HEIGHT pixels at
 * src, a byte each, into the LCD_SIZE bytes at dst. FlipH reverses each
 * row's pixels, FlipV the rows' order, and FlipHV both */
extern void pdVmsLcdBltAsm(void *dst, void *src);
extern void pdVmsLcdBltAsmFlipH(void *dst, void *src);
extern void pdVmsLcdBltAsmFlipV(void *dst, void *src);
extern void pdVmsLcdBltAsmFlipHV(void *dst, void *src);

/* pdVmsLcdWrite's packed copy of the image it last wrote to each LCD, by LCD
 * number */
Uint8 pdgVmsWork[LCDS][LCD_SIZE];

/* pack the pixels at src into dst, flipped as the PDD_LCD_FLAG_ in flag
 * says. any other flag packs them unflipped */
void pdVmsLcdBlt(void *dst, void *src, Uint32 flag);

Sint32 pdVmsLcdWrite(Uint32 port, void *data, Uint32 flag)
{
    Sint32 err;
    Uint8 *work;

    if (!pdVmsLcdIsReady(port)) {
        return PDD_LCDERR_NO_LCD;
    }
    work = pdgVmsWork[pdgLcdNo[port]];
    pdVmsLcdBlt(work, data, flag);
    err = kdSetBlockWrite(port, PDD_DEVTYPE_LCD, 0, 0, 0, work, LCD_WORDS);
    if (err < 0) {
        return PDD_LCDERR_BUSY;
    }
    return PDD_LCDERR_OK;
}

Sint32 pdVmsLcdWrite1(Uint32 port, void *data)
{
    Sint32 err;

    if (!pdVmsLcdIsReady(port)) {
        return PDD_LCDERR_NO_LCD;
    }
    err = kdSetBlockWrite(port, PDD_DEVTYPE_LCD, 0, 0, 0, data, LCD_WORDS);
    if (err < 0) {
        return PDD_LCDERR_BUSY;
    }
    return PDD_LCDERR_OK;
}

Sint32 pdVmsLcdIsReady(Uint32 port)
{
    const KDS_DEVICEINFO *info;
    KDS_LCDINFO lcd;
    Sint32 err;

    info = kdGetDeviceInfo(port);
    err = kdDevGetLCDInfo(&lcd, info);
    if (err < 0) {
        return false;
    }
    if (info->function != VMS_TYPE) {
        return false;
    }
    if (lcd.partition != LCD_PARTITION) {
        return false;
    }
    if (lcd.blocksize != LCD_SIZE) {
        return false;
    }
    if (lcd.writecount != LCD_WRITES) {
        return false;
    }
    if (lcd.direction != KDD_LCD_HV_00) {
        return false;
    }
    if (lcd.normally != KDD_LCD_NORMALLYWHITE) {
        return false;
    }
    return true;
}

void pdVmsLcdBlt(void *dst, void *src, Uint32 flag)
{
    switch (flag) {
    case PDD_LCD_FLAG_HFLIP:
        pdVmsLcdBltAsmFlipH(dst, src);
        break;
    case PDD_LCD_FLAG_VFLIP:
        pdVmsLcdBltAsmFlipV(dst, src);
        break;
    case PDD_LCD_FLAG_HVFLIP:
        pdVmsLcdBltAsmFlipHV(dst, src);
        break;
    default:
        pdVmsLcdBltAsm(dst, src);
        break;
    }
}
