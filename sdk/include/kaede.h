/* Kaede, the Maple bus driver's interface. the bus has four ports, A to D.
 * the device plugged into a port is the port's root device. a root device
 * has up to five expansion sockets, each for a further device.
 *
 * the driver talks to the devices in frames. a frame carries commands, and a
 * device answers a command with a response. once started, Kaede calls
 * kdSendFrame at each vertical blank. it calls kdRecvFrame when the frame's
 * Maple DMA ends.
 *
 * a caller queues at most one command for a device in each frame. the driver
 * keeps a standing command for each device it polls. it adds that command to
 * a frame in which the device has none queued.
 *
 * no call checks a device number or a port number */
#ifndef KAEDE_H
#define KAEDE_H
#include <sg_xpt.h>

/* how many device numbers there are, six for each port. a port's root device
 * has the first of its six, and its expansion sockets the other five */
#define KDD_DEV_MAX 24
#define KDD_DEV_A0 0
#define KDD_DEV_B0 6
#define KDD_DEV_C0 12
#define KDD_DEV_D0 18
#define KDD_DEV_A1 1
#define KDD_DEV_A2 2
#define KDD_DEV_A3 3
#define KDD_DEV_B1 7
#define KDD_DEV_B2 8
#define KDD_DEV_C1 13
#define KDD_DEV_C2 14
#define KDD_DEV_D1 19
#define KDD_DEV_D2 20

/* the functions a device can have, as bits of KDS_DEVICEINFO's function */
#define KDD_FUNC_CONTROLLER 0x00000001
#define KDD_FUNC_STORAGE 0x00000002
#define KDD_FUNC_LCD 0x00000004
#define KDD_FUNC_TIMER 0x00000008
#define KDD_FUNC_SOUNDINPUT 0x00000010
#define KDD_FUNC_ARGUN 0x00000020
#define KDD_FUNC_KEYBOARD 0x00000040
#define KDD_FUNC_LIGHTGUN 0x00000080
#define KDD_FUNC_VIBRATION 0x00000100

/* a response's code, as KDS_DEVICE's response holds it. a command left
 * unanswered reads as KDD_RES_NORESPONSE */
#define KDD_RES_DEVICESTATUS 0x05
#define KDD_RES_DEVICEALLSTATUS 0x06
#define KDD_RES_DEVICEREPLY 0x07
#define KDD_RES_DATATRANSFER 0x08
#define KDD_RES_NORESPONSE 0xff
#define KDD_RES_TRANSMITAGAIN 0xfc
#define KDD_RES_FILEERROR 0xfb

/* the driver's settings, which kdSetDriverMode sets and kdGetDriverMode
 * returns. a NOP is a word of a frame that carries no command */

/* how many NOPs a frame carries between its queued commands and its standing
 * ones. the driver starts with none */
#define KDD_MODE_OPTIMIZE 0
/* how many NOPs go before a command to the same port as the frame's last
 * header. a NOP's header names port A. the driver starts with 5 */
#define KDD_MODE_NOPCOUNT 1
/* the bus's timeout, in counts of 20 nanoseconds. a get returns the count's
 * low 16 bits. a set is stored, but never written to the bus */
#define KDD_MODE_TIMEOUT 2
/* bits ORed into the register that holds the bus's timeout, 0 at the start.
 * a set reaches the bus when the ports in light gun mode next change */
#define KDD_MODE_SPEED 3
/* how many failed device requests make the driver give an expansion device
 * up. the device then gets no standing command until its socket empties and
 * fills again. the driver starts with 10 */
#define KDD_MODE_DREQCOUNT 4
/* which words the driver byte-reverses, 0 or 1. under 0, the words at a
 * command's src or buf go as they are. so does a response. under 1, those
 * words are byte-reversed, and so is each word of a response. a set keeps
 * only its low bit. the driver starts with 0 */
#define KDD_MODE_DEVENDIAN 5
/* nonzero lets the driver print its diagnostics */
#define KDD_MODE_DEBUG 6
/* how many frames in a row a root device may leave unanswered before its
 * port reads as empty. the driver starts with 5 */
#define KDD_MODE_ROOTPLAY 7
/* the ports in light gun mode, a bit for each from port A in bit 0. a set
 * takes effect at the next send, and a get returns the ports in effect */
#define KDD_MODE_GUNMODE 8
/* the color that fills the screen while a light gun is read, or 0 for none.
 * the fill lasts from a frame's receipt until the next send */
#define KDD_MODE_AUTOFLASH 9

/* named settings of KDD_MODE_OPTIMIZE. the driver reads each as its number,
 * a count of NOPs */
#define KDD_OPTIMIZE_NONE 0
#define KDD_OPTIMIZE_8MS 1
#define KDD_OPTIMIZE_4MS 2
#define KDD_OPTIMIZE_2MS 3
#define KDD_OPTIMIZE_1MS 4

/* a port's state. each frame received updates it, but for the unanswered
 * frames KDD_MODE_ROOTPLAY allows, which only count */
typedef struct {
    /* the source address in the root device's response. its low five bits
     * mark the expansion sockets in use. it is 0 once the root device has
     * left more than KDD_MODE_ROOTPLAY frames in a row unanswered */
    Uint8 lmon;
    Uint8 lmold; /* lmon before the last update */
    Uint8 lmcon; /* the bits of lmon the last update set */
    Uint8 lmremv; /* the bits of lmon the last update cleared */
    Uint32 playcount; /* frames in a row the root device left unanswered */
} KDS_PORT;

/* a device's state as of the last frame received */
typedef struct {
    Uint8 on; /* 1 while the device is present */
    Uint8 old; /* on as of the frame before */
    Uint8 connect; /* 1 for the frame that finds the device */
    Uint8 remove; /* 1 for the frame that loses it */
    /* the four bytes of its response's header. response is the KDD_RES_
     * code. dst_ap and src_ap are the addresses the response goes to and
     * comes from. datasize counts its data words */
    Uint8 response;
    Uint8 dst_ap;
    Uint8 src_ap;
    Uint8 datasize;
    /* the response to the last command sent to the device, from its header.
     * the second frame sent after the one it answers reuses its memory */
    void *recvdata;
    /* -1 for KDD_RES_NORESPONSE, and 0 for any other code below 0xe0. for a
     * code from 0xe0 up, it is the word after the response's header */
    Sint32 errcode;
    Uint32 reserved[2];
} KDS_DEVICE;

/* the byte of a device's recvdata where a controller's condition starts */
#define KD_CONDITION_AT 8

/* a device's description of itself, as the driver reads it when the device
 * connects. with no device, it is zeros but for a product_name of "(none)",
 * padded with spaces */
typedef struct {
    Uint32 function; /* KDD_FUNC_ bits */
    /* a 4-byte word for each function it has, three at most, ordered from
     * the highest function bit */
    Uint8 fd[3][4];
    Uint8 is_root; /* 1 for a port's root device */
    Uint8 area_code;
    /* a root device has a direction, 0 to 3, for each of its first two
     * expansion sockets. an expansion device has its own direction in [0],
     * and 0 in [1] */
    Uint8 connector_dir[2];
    char product_name[32]; /* ends in a NUL */
    char license[64]; /* ends in a NUL */
    Uint16 stdby_pow;
    Uint16 max_pow;
} KDS_DEVICEINFO;

/* each KDS_ record from here to KDS_VIBRATIONINFO is one function's fd word,
 * as its kdDevGet call decodes it */
typedef struct {
    Uint32 button;
} KDS_CONTROLLERINFO;

/* the values of KDS_LCDINFO's normally and direction */
#define KDD_LCD_NORMALLYWHITE 0
#define KDD_LCD_NORMALLYBLACK 1
#define KDD_LCD_HV_00 0
#define KDD_LCD_HV_01 1
#define KDD_LCD_HV_10 2
#define KDD_LCD_HV_11 3
typedef struct {
    Uint16 partition; /* how many partitions the LCD has */
    Uint16 blocksize; /* a block's bytes */
    Uint16 writecount; /* how many writes a block takes */
    Uint8 direction; /* a KDD_LCD_HV_ value */
    Uint8 normally; /* a KDD_LCD_NORMALLY value */
} KDS_LCDINFO;

typedef struct {
    Uint16 partition; /* how many partitions the storage has */
    Uint16 blocksize; /* a block's bytes */
    Uint16 writecount; /* how many writes a block takes */
    Uint16 readcount; /* how many reads a block takes */
    Uint16 removal;
    Uint16 reserved; /* never written */
} KDS_STORAGEINFO;

typedef struct {
    Uint8 write_timer;
    Uint8 read_timer;
    Uint8 button;
    Uint8 alarm;
} KDS_TIMERINFO;

typedef struct {
    Uint32 function;
} KDS_SIPINFO;

/* KDS_GUNINFO decodes KDD_FUNC_ARGUN's fd word, not KDD_FUNC_LIGHTGUN's */
typedef struct {
    Uint32 button;
} KDS_GUNINFO;

typedef struct {
    Uint32 vn;
    Uint32 se;
} KDS_VIBRATIONINFO;

/* how many frames the driver keeps: it builds one while the other is on the
 * bus */
#define KD_FRAMES 2
/* Kaede's counts since it started. each [KD_FRAMES] array has an entry for
 * each of the two frames, filled in turn */
typedef struct {
    /* frames sent. a frame sent while a bus error is pending goes uncounted
     */
    Uint32 send_count;
    Uint32 recv_count; /* frames received */
    Uint32 vbin_count; /* vertical blanks */
    Uint32 dmaend_count; /* frames whose Maple DMA ended */
    Uint32 cannot_send_count; /* sends the driver refused */
    Uint32 blocked_count; /* nothing counts it: it stays 0 */
    Uint32 total_vover_count; /* vertical blanks during a frame's transfer */
    /* the bus's four error interrupts, as each send finds them pending */
    Uint32 error_count[4];
    Uint16 send_line[KD_FRAMES]; /* the scan line at the frame's send */
    /* the scan line at the frame's receipt. each vertical blank during its
     * transfer adds the line a vertical blank starts on */
    Uint16 recv_line[KD_FRAMES];
    Uint16 vover_count[KD_FRAMES]; /* vertical blanks during its transfer */
} KDS_SYSTEMINFO;

typedef struct {
    Uint32 enable;
    Uint32 port;
    Uint32 current_port;
} KDS_GUNMODEINFO;

/* start Kaede on two buffers of the caller's, and return 0. it chains
 * Kaede's interrupt handlers and enables every device. on a system bus of
 * revision 1 or below, port D's devices stay disabled.
 *
 * the driver uses each buffer from its first 32-byte boundary, uncached.
 * from there recvbuf holds 48 response areas of 1 KiB, two for each device.
 * sendbuf holds the two frames, the second 12 KiB after the first. nothing
 * checks a frame's length */
Sint32 kdInitSystem(void *recvbuf, void *sendbuf);
/* start Kaede as kdInitSystem does, but enable only the num devices devmap
 * lists. recvbuf[i] holds the two response areas of devmap[i], 2 KiB from
 * its first 32-byte boundary. sendbuf holds the two frames, the second num
 * KiB after the first. a port's devices are read only when devmap lists its
 * root device */
Sint32 kdInitSystemEx(Sint32 *devmap, void **recvbuf, void *sendbuf,
                      Sint32 num);
/* stop Kaede: mask the Maple interrupts, unchain the handlers and stop the
 * bus's DMA */
/* @bug the original leaves its vertical blank handler chained, so
 * kdSendFrame still runs at each vertical blank. a later kdInitSystem or
 * kdInitSystemEx chains the handler a second time. the GCC port unchains
 * it */
void kdExitSystem(void);
/* Kaede's own record of its counts, which go on changing */
const KDS_SYSTEMINFO *kdGetSystemInfo(void);

/* kdSendFrame sends the frame built since the last send, and starts the
 * next. kdRecvFrame reads the responses to the frame last sent, and calls
 * the callbacks that are due. Kaede's handlers call both.
 *
 * each returns 0, or below 0 when it sends or receives nothing. -3 means a
 * call out of turn. a send is out of turn until the last frame is received.
 * a receive is out of turn when no frame awaits it. -1 means the Maple DMA
 * is running, and -2 that the driver's semaphore is held. before Kaede is
 * started, kdSendFrame sends nothing and returns 0.
 *
 * a receive that returns -2 is pending. the calls below that queue a command
 * try it again */
Sint32 kdSendFrame(void);
Sint32 kdRecvFrame(void);

/* kdSetDriverMode sets the KDD_MODE_ setting type to mode, and returns 0.
 * kdGetDriverMode returns the setting. each returns -1 for a type that isn't
 * a KDD_MODE_ value */
Sint32 kdSetDriverMode(Sint32 type, Sint32 mode);
Sint32 kdGetDriverMode(Sint32 type);

/* device's state, device's description and port's state. each is Kaede's own
 * record, which every frame updates in place */
const KDS_DEVICE *kdGetDevice(Sint32 device);
const KDS_DEVICEINFO *kdGetDeviceInfo(Sint32 device);
const KDS_PORT *kdGetPortStatus(Sint32 port);
/* 1 while seqno numbers the last command to device whose frame was received,
 * and 0 otherwise. a standing command takes a sequence number too, so the 1
 * may last a single frame */
Sint32 kdGetStatus(Sint32 device, Sint32 seqno);
/* kdIsChanged returns nonzero once a frame has found device connected or
 * removed. kdRecognizeChanged has the next frame received clear that. the
 * same frame sets it again if it finds another change */
Sint32 kdIsChanged(Sint32 device);
void kdRecognizeChanged(Sint32 device);
/* have handler called at the end of each frame's Maple DMA, after Kaede's
 * kdRecvFrame. no is the handler's slot, 0 to 31, and a null handler empties
 * it. a no above 31 changes nothing. a handler runs with every interrupt
 * masked */
void kdSetHandler(Uint32 no, void (*handler)(void));

/* each call from here to kdSetTransmitAgain queues a command for device in
 * the frame being built. it returns the command's sequence number, 1 or
 * above. it returns -1 when device has a command queued already, and -2
 * while the driver's semaphore is held. before it returns, whatever the
 * result, it tries a pending receive again.
 *
 * func is a KDD_FUNC_ bit. pt, phase and block go to the device packed in
 * one word. pt takes its top byte, phase the next, and block the rest. size
 * counts the 4-byte words at src or buf. kdSetARControl and kdSetFT4Control
 * send one word of buf */
Sint32 kdSetDeviceRequest(Sint32 device);
Sint32 kdSetAllStatusRequest(Sint32 device);
Sint32 kdSetDeviceReset(Sint32 device);
Sint32 kdSetDeviceKill(Sint32 device);
Sint32 kdSetGetCondition(Sint32 device, Sint32 func);
Sint32 kdSetGetMediaInfo(Sint32 device, Sint32 func, Sint32 pt);
Sint32 kdSetBlockRead(Sint32 device, Sint32 func, Sint32 pt, Sint32 phase,
                      Sint32 block);
Sint32 kdSetBlockWrite(Sint32 device, Sint32 func, Sint32 pt, Sint32 phase,
                       Sint32 block, const void *src, Sint32 size);
Sint32 kdSetGetLastError(Sint32 device, Sint32 func, Sint32 pt, Sint32 phase,
                         Sint32 block);
Sint32 kdSetARControl(Sint32 device, const void *buf);
Sint32 kdSetFT4Control(Sint32 device, const void *buf);
Sint32 kdSetSetCondition(Sint32 device, Sint32 func, const void *buf,
                         Sint32 size);
Sint32 kdSetTransmitAgain(Sint32 device);
/* add port's reset pattern to the frame being built, and return 0. the call
 * takes no semaphore. it tries a pending receive again too */
Sint32 kdSetResetPattern(Sint32 port);

/* the fd word of func, a KDD_FUNC_ bit, or null when dev lacks the
 * function */
const Uint8 *kdDevGetFD(const KDS_DEVICEINFO *dev, Uint32 func);
/* each decodes its function's fd word into *sinfo and returns 0. it returns
 * -1, and leaves *sinfo alone, when info lacks the function */
Sint32 kdDevGetControllerInfo(KDS_CONTROLLERINFO *sinfo,
                              const KDS_DEVICEINFO *info);
Sint32 kdDevGetStorageInfo(KDS_STORAGEINFO *sinfo, const KDS_DEVICEINFO *info);
Sint32 kdDevGetSIPInfo(KDS_SIPINFO *sinfo, const KDS_DEVICEINFO *info);
Sint32 kdDevGetLCDInfo(KDS_LCDINFO *sinfo, const KDS_DEVICEINFO *info);
Sint32 kdDevGetTimerInfo(KDS_TIMERINFO *sinfo, const KDS_DEVICEINFO *info);
Sint32 kdDevGetGunInfo(KDS_GUNINFO *sinfo, const KDS_DEVICEINFO *info);
Sint32 kdDevGetVibrationInfo(KDS_VIBRATIONINFO *sinfo,
                             const KDS_DEVICEINFO *info);

/* store the driver's version in *major and *minor. either may be null */
void kdGetVersion(Sint32 *major, Sint32 *minor);

/* a callback for one command. kdRecvFrame calls it once, when kdGetStatus
 * first returns 1 for device and seqno. dev and info are kdGetDevice's and
 * kdGetDeviceInfo's records. it runs with every interrupt masked */
typedef void (*KD_CALLBACK)(Sint32 device, Sint32 seqno, KDS_DEVICE *dev,
                            KDS_DEVICEINFO *info);
/* register func as the callback for device's command seqno, and return 0.
 * Kaede has two callback slots for a device. the call takes one by whether a
 * frame awaits receipt, and replaces what it holds */
Sint32 kdSetCallback(Sint32 device, KD_CALLBACK func, Sint32 seqno);
/* each Ex call queues its command as the call it is named for does. it
 * registers cbfunc for the command, and holds the semaphore over both. it
 * returns what that call returns. a command that isn't queued registers
 * nothing. an Ex call that returns -2 tries no pending receive */
Sint32 kdSetDeviceRequestEx(Sint32 device, KD_CALLBACK cbfunc);
Sint32 kdSetAllStatusRequestEx(Sint32 device, KD_CALLBACK cbfunc);
Sint32 kdSetDeviceResetEx(Sint32 device, KD_CALLBACK cbfunc);
Sint32 kdSetDeviceKillEx(Sint32 device, KD_CALLBACK cbfunc);
Sint32 kdSetGetConditionEx(Sint32 device, Sint32 func, KD_CALLBACK cbfunc);
Sint32 kdSetGetMediaInfoEx(Sint32 device, Sint32 func, Sint32 pt,
                           KD_CALLBACK cbfunc);
Sint32 kdSetBlockReadEx(Sint32 device, Sint32 func, Sint32 pt, Sint32 phase,
                        Sint32 block, KD_CALLBACK cbfunc);
Sint32 kdSetBlockWriteEx(Sint32 device, Sint32 func, Sint32 pt, Sint32 phase,
                         Sint32 block, const void *src, Sint32 size,
                         KD_CALLBACK cbfunc);
Sint32 kdSetGetLastErrorEx(Sint32 device, Sint32 func, Sint32 pt, Sint32 phase,
                           Sint32 block, KD_CALLBACK cbfunc);
Sint32 kdSetARControlEx(Sint32 device, const void *buf, KD_CALLBACK cbfunc);
Sint32 kdSetFT4ControlEx(Sint32 device, const void *buf, KD_CALLBACK cbfunc);
Sint32 kdSetSetConditionEx(Sint32 device, Sint32 func, const void *buf,
                           Sint32 size, KD_CALLBACK cbfunc);

/* light guns, on the ports KDD_MODE_GUNMODE puts in light gun mode. after
 * it receives a frame, Kaede scans those ports' triggers. the scan picks the
 * first gun whose trigger was just pulled. Kaede then lets that gun latch its
 * position, and the next send stores it.
 *
 * kdSetGunCallback gives a function to call before each scan. a result of 0
 * skips the scan. kdSetGunTrigger picks port's gun itself, until the next
 * scan or send. kdGetGunPosition stores the last position in *x and *y.
 * kdGetGunLatchedPort returns the port whose gun latched for the last send,
 * or -1 for none */
void kdSetGunCallback(Sint32 (*func)(void));
void kdSetGunTrigger(Uint32 port);
void kdGetGunPosition(Sint32 *x, Sint32 *y);
Sint32 kdGetGunLatchedPort(void);
/* the Maple bus timeout, in microseconds, while any port is in light gun
 * mode */
extern const Sint32 kdgGunModeTimeout;

Sint32 kdSetUniCommand(Sint32 device, Sint32 func, char command,
                       const void *data, Sint32 size);

#endif
