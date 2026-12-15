/* the Maple bus driver's own state and steps, which mpapi.c, mpdrv.c and
 * mpgbl.c share. kaede.h describes the bus, and what a caller of Kaede
 * sees */
#ifndef MAPLE_DRIVER_H
#define MAPLE_DRIVER_H
#include <kaede.h>
#include <sg_xpt.h>

/* the bus's ports, A to D */
#define MPDRV_PORTS 4
/* how many device numbers a port has: its root device's, then one for each
 * expansion socket */
#define MPDRV_PORT_DEVICES (KDD_DEV_MAX / MPDRV_PORTS)
/* the parts of a Maple address. MPDRV_ADDRESS_PORT holds its port number,
 * from bit MPDRV_ADDRESS_PORT_SHIFT up. MPDRV_ADDRESS_ROOT marks a root
 * device, and MPDRV_ADDRESS_SOCKETS holds an expansion device's socket bit.
 * a command's source address is its port's bits alone */
#define MPDRV_ADDRESS_PORT 0xc0
#define MPDRV_ADDRESS_PORT_SHIFT 6
#define MPDRV_ADDRESS_ROOT 0x20
#define MPDRV_ADDRESS_SOCKETS 0x1f

/* a command's code. the codes down to MPDRV_CMD_GETCOND can be a device's
 * standing command. a frame carries each enabled device's standing command,
 * unless the device has a command queued. MPDRV_CMD_NONE sends nothing */
#define MPDRV_CMD_NONE 0
#define MPDRV_CMD_DREQ 1
#define MPDRV_CMD_ALLSTATREQ 2
#define MPDRV_CMD_DRESET 3
#define MPDRV_CMD_DKILL 4
#define MPDRV_CMD_GETCOND 9
/* the standing command of an expansion device the driver takes as absent. it
 * sends nothing either. a device is absent while its socket is empty, and
 * once a frame has sent it MPDRV_CMD_DKILL. it is also absent once its
 * retries pass _mp->dreqcount */
#define MPDRV_CMD_ABSENT 0xff
/* codes that are never standing: only their own mpdrv_set_ calls queue
 * them */
#define MPDRV_CMD_GETMINFO 10
#define MPDRV_CMD_BREAD 11
#define MPDRV_CMD_BWRITE 12
#define MPDRV_CMD_GETLERR 13
#define MPDRV_CMD_SETCOND 14
#define MPDRV_CMD_FT4CTRL 15
#define MPDRV_CMD_ARCTRL 16
#define MPDRV_CMD_TRANSAGAIN 0xfc

/* a frame is a run of commands and patterns, each opened by a header word.
 * a header names its port in the two bits from MPDRV_HEADER_PORT_SHIFT. it
 * names its pattern in the three bits from MPDRV_PATTERN_SHIFT.
 * MPDRV_LAST_HEADER marks the frame's last header.
 *
 * pattern 0 opens a command. the address of the response's area follows its
 * header. the command word comes next, and then the command's other words.
 * the header's low byte counts those other words.
 *
 * every other pattern is a header alone. MPDRV_PATTERN_NOP is a NOP, and
 * MPDRV_PATTERN_RESET resets its port. MPDRV_PATTERN_GUN_ON has its port's
 * light gun latch where it sees the beam. kdExecGun sends it in a DMA of its
 * own. MPDRV_PATTERN_GUN_OFF is its pair, which only mpdrv_sdckbdisable
 * writes */
#define MPDRV_HEADER_PORT_SHIFT 16
#define MPDRV_PATTERN_SHIFT 8
#define MPDRV_HEADER_PORT(port) ((port) << MPDRV_HEADER_PORT_SHIFT)
#define MPDRV_PATTERN_GUN_ON (2 << MPDRV_PATTERN_SHIFT)
#define MPDRV_PATTERN_RESET (3 << MPDRV_PATTERN_SHIFT)
#define MPDRV_PATTERN_GUN_OFF (4 << MPDRV_PATTERN_SHIFT)
#define MPDRV_PATTERN_NOP (7 << MPDRV_PATTERN_SHIFT)
#define MPDRV_LAST_HEADER 0x80000000

/* a device as the driver keeps it. the members KDS_DEVICE has too mean what
 * kaede.h says of them there */
struct maple_device {
    Uint8 on;
    Uint8 old;
    Uint8 connect;
    Uint8 remove;
    /* MPDRV_CMD_ codes, each MPDRV_CMD_NONE for none. command is the standing
     * command, and old_command its value before the last frame received.
     * queued is the command in the frame being built. sent is the command
     * the last frame carried */
    Uint8 command;
    Uint8 old_command;
    Uint8 queued;
    Uint8 sent;
    Uint8 response;
    Uint8 dst_ap;
    Uint8 src_ap;
    Uint8 datasize;
    Uint8 changed; /* nonzero once a frame found it connected or removed */
    /* mpdrv_recognize sets it. the next frame received clears it, and
     * changed with it */
    Uint8 recognized;
    Uint8 unk_0e[2];
    void *recvdata;
    Sint32 errcode;
    /* sequence numbers, each 0 for none. queued_seq is the queued command's,
     * and sent_seq the sent command's. done_seq is that of the last command
     * whose frame was received */
    Sint32 queued_seq;
    Sint32 sent_seq;
    Sint32 done_seq;
    /* an expansion device's count toward _mp->dreqcount. a socket newly in
     * use adds 1. so does each MPDRV_CMD_DREQ that isn't answered with
     * KDD_RES_DEVICESTATUS. once the count passes _mp->dreqcount, the device
     * is absent and the count is 0 again. the count is also 0 once the socket
     * empties, or a frame has sent MPDRV_CMD_DKILL */
    Uint32 retries;
    Uint8 unk_28[4];
};

/* the driver's state. each tag_ member holds four characters that name the
 * part after it, from 'PORT' to 'END '. mpdrv_init_globals stores them, and
 * nothing reads them */
struct mp_context {
    Uint32 tag_port;
    KDS_PORT port[MPDRV_PORTS];
    Uint32 tag_dev;
    struct maple_device device[KDD_DEV_MAX];
    Uint32 tag_info;
    KDS_DEVICEINFO info[KDD_DEV_MAX];
    Uint32 tag_enbl;
    /* nonzero for each device the driver is started for. only these get
     * standing commands, and only their responses are read. mpdrv_init
     * stores 'R' for a root device and 'E' for an expansion device.
     * mpdrv_init_ex stores 'r' and 'e' */
    char enable[KDD_DEV_MAX];
    Uint32 tag_stat;
    /* the ports in light gun mode, a bit for each. gunmode holds the ports
     * mpdrv_gunmode asks for. active_gunmode holds the ports in effect, and
     * mpdrv_get_gunmode returns it. where the two differ, mpdrv_frame_send
     * copies gunmode to active_gunmode and sets the bus's timeout to match */
    Sint32 gunmode;
    Sint32 active_gunmode;
    Uint8 unk_fb4[8];
    Sint32 autoflash; /* KDD_MODE_AUTOFLASH's setting */
    Sint32 received; /* 0 from a frame's send until its receive, and 1 after */
    /* the caller's two buffers, as mpdrv_init and mpdrv_init_ex take them.
     * each address is rounded up to a multiple of 32, and points into P2,
     * the uncached area. under mpdrv_init_ex, recvbuf is the address of the
     * caller's table of areas */
    Uint32 sendbuf;
    Uint32 recvbuf;
    /* last_cmd points to the last item of the frame being built. an item is
     * a command, a pattern or a run of NOPs. last_cmd_words counts the
     * item's words, so the next item starts at last_cmd + last_cmd_words */
    Uint32 *last_cmd;
    Uint8 unk_fd0[8];
    Sint32 last_cmd_words;
    Sint32 send_size; /* the bytes of the frame being built */
    /* the next command's sequence number, which counts from 1 to 0x7fffffff
     * and wraps to 1 */
    Sint32 next_seq;
    Uint32 tag_radr;
    /* each device's two response areas, of MPDRV_RESPONSE_SIZE bytes each. a
     * command queued while recv_side is s is answered in recv_data[s]. under
     * mpdrv_init, recvbuf holds every device's first area, then every
     * second. under mpdrv_init_ex, a listed device's two areas lie together
     * in its own buffer. every other device's pointers are null */
    Uint32 *recv_data[KD_FRAMES][KDD_DEV_MAX];
    /* the frame buffers: one is built while the other is sent */
    Uint8 *send_frame[KD_FRAMES];
    void *last_send; /* the frame mpdrv_frame_send sent last */
    /* recv_side picks the response areas of the frame being built, and
     * send_side its buffer. mpdrv_frame_send flips both */
    Sint32 recv_side;
    Sint32 send_side;
    Uint32 tag_tout;
    Sint32 timeout; /* the bus's timeout, as MPDRV_TIMEOUT packs a count */
    Sint32 swapmode; /* an MPDRV_SWAP_ value */
    Sint32 debugmode; /* nonzero lets mpdrv_dpf print */
    Sint32 nopcount; /* KDD_MODE_NOPCOUNT's setting */
    Sint32 speed; /* KDD_MODE_SPEED's setting */
    Uint32 tag_drqc;
    Uint32 dreqcount; /* KDD_MODE_DREQCOUNT's setting */
    Uint32 rootplay; /* KDD_MODE_ROOTPLAY's setting */
    /* KDD_MODE_OPTIMIZE's setting, which mpdrv_optimize stores in both. the
     * driver reads only nops */
    Sint32 optimize;
    Sint32 nops;
    /* nonzero while a receive is pending: kdRecvFrame found the semaphore
     * held. the next kdRecvFrame that receives a frame clears it */
    Bool recv_pending;
    Uint32 unk_10ec;
    Uint32 tag_func;
    volatile Sint32 *reg; /* the Maple bus's registers, a word each */
    Uint32 tag_end;
};
/* swapmode's values: which words the driver byte-reverses. MPDRV_SWAP_DATA
 * reverses a command's data words alone. MPDRV_SWAP_COMMAND reverses a
 * command's other words instead: the command word and the extra words. it
 * also reverses each word of a response, in place */
#define MPDRV_SWAP_DATA 0
#define MPDRV_SWAP_COMMAND 1
/* the Maple bus's registers, as indexes into reg. MPDRV_REG_DMA_TABLE takes
 * the address of the frame the DMA sends. a 1 in MPDRV_REG_DMA_ENABLE
 * enables the DMA. a 1 written to MPDRV_REG_DMA_START starts it, while
 * MPDRV_REG_DMA_TRIGGER holds 0. MPDRV_REG_DMA_START then reads 1 until the
 * DMA ends. MPDRV_REG_SYSTEM holds the bus's timeout and its speed bits.
 * MPDRV_REG_DMA_RANGE holds the megabytes of memory the DMA may reach */
#define MPDRV_REG_DMA_TABLE 1
#define MPDRV_REG_DMA_TRIGGER 4
#define MPDRV_REG_DMA_ENABLE 5
#define MPDRV_REG_DMA_START 6
#define MPDRV_REG_SYSTEM 32
#define MPDRV_REG_DMA_RANGE 35
/* the bus's timeout is a count of MPDRV_TIMEOUT_UNIT nanoseconds.
 * MPDRV_TIMEOUT packs a count as MPDRV_REG_SYSTEM and mp_context's timeout
 * hold it. the driver starts at MPDRV_START_TIMEOUT, a millisecond.
 * mpdrv_frame_send returns to it when the last port leaves light gun mode */
#define MPDRV_TIMEOUT_SHIFT 16
#define MPDRV_TIMEOUT(count) ((Uint32)(count) << MPDRV_TIMEOUT_SHIFT)
#define MPDRV_TIMEOUT_UNIT 20
#define MPDRV_START_TIMEOUT 50000
/* the bytes of each response area in recv_data */
#define MPDRV_RESPONSE_SIZE 0x400
/* what a frame's send or receive returns when it does nothing.
 * MPDRV_DMA_BUSY means the Maple DMA is running. MPDRV_NOT_READY means a
 * call out of turn: a send with a frame unreceived, or a receive with none.
 * MPDRV_SEMAPHORE_TAKEN means the semaphore is held, and the mpdrv_set_
 * calls return it too */
#define MPDRV_DMA_BUSY (-1)
#define MPDRV_NOT_READY (-3)
#define MPDRV_SEMAPHORE_TAKEN (-2)

/* points to the driver's semaphore, a byte that is 0 while free. tas takes
 * it, and a 0 written frees it. a call holds it while it changes the frame
 * being built, or sends or receives a frame. Kaede's start moves the pointer
 * into P2 */
extern char *_mp_SemaphoreAddress;

/* the driver's state, and the pointer mpdrv_init and mpdrv_init_ex aim at
 * it */
extern struct mp_context _mp_Context;
extern struct mp_context *_mp;
/* each device's Maple address. its top two bits hold the port. bit 5 marks a
 * root device, and one of bits 0 to 4 an expansion socket */
extern const Uint8 _mp_Per2APTable[KDD_DEV_MAX];
/* each port's root device number */
extern const Sint32 _mp_RootDeviceNo[MPDRV_PORTS];
/* the driver's version, as kdGetVersion stores it */
extern const Sint32 _mp_MajorVersion;
extern const Sint32 _mp_MinorVersion;

/* the driver's start, stop and frames, behind Kaede's calls. mpdrv_init and
 * mpdrv_init_ex start the driver as kdInitSystem and kdInitSystemEx say.
 * each queues a device request for every enabled root device, and returns
 * 0. mpdrv_init reads neither send_bytes nor recv_bytes. mpdrv_exit waits a
 * while for a DMA under way, stops the bus's DMA, and returns 0.
 *
 * mpdrv_frame_send completes the frame being built and starts its DMA. it
 * returns 0, or one of the three results above. a receive takes three
 * calls. mpdrv_frame_recv_pre takes the semaphore and returns 0, or returns
 * one of the three results. mpdrv_frame_recv_main reads each enabled
 * device's response. mpdrv_frame_recv_post marks the frame received and
 * frees the semaphore. the last two return 0 */
Sint32 mpdrv_init(void *sendbuf, Sint32 send_bytes, void *recvbuf,
                  Sint32 recv_bytes);
Sint32 mpdrv_init_ex(Sint32 *devmap, void **recvbuf, void *sendbuf, Sint32 num);
Sint32 mpdrv_exit(void);
Sint32 mpdrv_frame_send(void);
Sint32 mpdrv_frame_recv_pre(void);
Sint32 mpdrv_frame_recv_main(void);
Sint32 mpdrv_frame_recv_post(void);
/* the setters and getters behind kdSetDriverMode and kdGetDriverMode.
 * kaede.h's KDD_MODE_ values say what each setting does, and what its getter
 * returns */
void mpdrv_timeout(Sint32 value);
void mpdrv_nopcount(Sint32 value);
void mpdrv_speed(Sint32 value);
void mpdrv_debugmode(Sint32 value);
void mpdrv_dreqcount(Sint32 value);
void mpdrv_optimize(Sint32 value);
void mpdrv_rootplay(Sint32 value);
void mpdrv_gunmode(Sint32 value);
void mpdrv_autoflash(Sint32 value);
Sint32 mpdrv_get_timeout(void);
Sint32 mpdrv_get_swapmode(void);
Sint32 mpdrv_get_nopcount(void);
Sint32 mpdrv_get_speed(void);
Sint32 mpdrv_get_debugmode(void);
Sint32 mpdrv_get_dreqcount(void);
Sint32 mpdrv_get_optimize(void);
Sint32 mpdrv_get_rootplay(void);
Sint32 mpdrv_get_gunmode(void);
Sint32 mpdrv_get_autoflash(void);
/* the functions behind kdGetDeviceInfo, kdGetPortStatus, kdGetStatus,
 * kdIsChanged, kdRecognizeChanged and kdGetVersion, in that order */
const KDS_DEVICEINFO *mpdrv_get_deviceinfo(Sint32 device);
const KDS_PORT *mpdrv_get_portstatus(Sint32 port);
Sint32 mpdrv_stat(Sint32 device, Sint32 seqno);
Sint32 mpdrv_ischanged(Sint32 device);
void mpdrv_recognize(Sint32 device);
void mpdrv_get_version(Sint32 *major, Sint32 *minor);

/* give the driver its starting state, for mpdrv_init and mpdrv_init_ex. it
 * clears every port and device, and gives each setting its starting value.
 * it cuts the buffers at _mp->sendbuf and _mp->recvbuf into frames and
 * response areas. it enables every device, but for port D's on a system bus
 * of revision 1 or below */
void mpdrv_init_globals(void);
/* add count NOPs to the frame being built, and return 0 */
Sint32 mpdrv_insertnop(Sint32 count);
/* end the frame being built: set MPDRV_LAST_HEADER in the word at
 * _mp->last_cmd, and return 0. after a run of NOPs, that word is the run's
 * first NOP. the call takes no semaphore */
Sint32 mpdrv_set_end_ns(void);
/* update port's state from its root device's response to the frame last
 * received. the first _mp->rootplay unanswered frames in a row change only
 * playcount. past them, each unanswered frame sets lmon to 0, and
 * mpdrv_check_port returns -1. it returns 0 for any other frame */
Sint32 mpdrv_check_port(Sint32 port);
/* update device's state from its response to the frame last received, and
 * return 0. port is device's port. an expansion device is read against the
 * port's state, so mpdrv_check_port goes first */
Sint32 mpdrv_make_devicedata(Sint32 device, Sint32 port);
/* addr's low 28 bits, the form in which the Maple DMA takes an address */
void *mpdrv_v2p(void *addr);

/* print a diagnostic, while _mp->debugmode is nonzero. it formats its
 * arguments as vsprintf does, and passes the text to _mpdrv_dbg_out unless
 * that is null. the text and its NUL must fit in 256 bytes */
void mpdrv_dpf(const char *format, ...);
/* reverse the byte order of each of the count words at words, in place, and
 * return 0. count must be 1 or more */
Sint32 mpdrv_swaplong(Uint32 *words, Sint32 count);

/* set _mp->swapmode to value's low bit */
void mpdrv_swapmode(Sint32 value);

/* add command for device to the frame being built, as device's queued
 * command, and return its sequence number. when device has a command queued
 * already, it adds nothing and returns -1.
 *
 * the command carries count data words from data, then extra_count extra
 * words from extra. _mp->swapmode says which of them are byte-reversed.
 * count and extra_count are 0 or above, and their sum fits in a byte. the
 * device's response goes to its area in _mp->recv_data.
 *
 * when the frame's last header names device's port, _mp->nopcount NOPs go in
 * first. nothing checks the frame's length, and the call takes no
 * semaphore */
Sint32 mpdrv_setcmd(Sint32 device, Uint8 command, const void *data,
                    Sint32 count, const void *extra, Sint32 extra_count);
/* add command as mpdrv_setcmd does, whatever device has queued, and return
 * 0. the command gets no sequence number, and device's queued command stays
 * as it is */
Sint32 mpdrv_setcmd_force(Sint32 device, Uint8 command, const void *data,
                          Sint32 count, const void *extra, Sint32 extra_count);

/* each call from here to mpdrv_set_setcond_ns queues its command for device
 * through mpdrv_setcmd, and returns what that returns. its arguments are
 * those of the kdSet call for the command, as kaede.h describes them.
 *
 * a call without _ns takes the semaphore around the queueing. when the
 * semaphore is held, it says so through mpdrv_dpf and returns
 * MPDRV_SEMAPHORE_TAKEN. an _ns call leaves the semaphore to its caller */
Sint32 mpdrv_set_dreq(Sint32 device);
Sint32 mpdrv_set_allstatreq(Sint32 device);
Sint32 mpdrv_set_dreset(Sint32 device);
Sint32 mpdrv_set_dkill(Sint32 device);
Sint32 mpdrv_set_getcond(Sint32 device, Sint32 func);
Sint32 mpdrv_set_getminfo(Sint32 device, Sint32 func, Sint32 pt);
Sint32 mpdrv_set_bread(Sint32 device, Sint32 func, Sint32 pt, Sint32 phase,
                       Sint32 block);
Sint32 mpdrv_set_bwrite(Sint32 device, Sint32 func, Sint32 pt, Sint32 phase,
                        Sint32 block, const void *src, Sint32 size);
Sint32 mpdrv_set_getlerr(Sint32 device, Sint32 func, Sint32 pt, Sint32 phase,
                         Sint32 block);
Sint32 mpdrv_set_arctrl(Sint32 device, const void *buf);
Sint32 mpdrv_set_ft4ctrl(Sint32 device, const void *buf);
Sint32 mpdrv_set_setcond(Sint32 device, Sint32 func, const void *buf,
                         Sint32 size);
Sint32 mpdrv_set_transagain(Sint32 device);
Sint32 mpdrv_set_dreq_ns(Sint32 device);
Sint32 mpdrv_set_allstatreq_ns(Sint32 device);
Sint32 mpdrv_set_dreset_ns(Sint32 device);
Sint32 mpdrv_set_dkill_ns(Sint32 device);
Sint32 mpdrv_set_getcond_ns(Sint32 device, Sint32 func);
Sint32 mpdrv_set_getminfo_ns(Sint32 device, Sint32 func, Sint32 pt);
Sint32 mpdrv_set_bread_ns(Sint32 device, Sint32 func, Sint32 pt, Sint32 phase,
                          Sint32 block);
Sint32 mpdrv_set_bwrite_ns(Sint32 device, Sint32 func, Sint32 pt, Sint32 phase,
                           Sint32 block, const void *src, Sint32 size);
Sint32 mpdrv_set_getlerr_ns(Sint32 device, Sint32 func, Sint32 pt, Sint32 phase,
                            Sint32 block);
Sint32 mpdrv_set_arctrl_ns(Sint32 device, const void *buf);
Sint32 mpdrv_set_ft4ctrl_ns(Sint32 device, const void *buf);
Sint32 mpdrv_set_setcond_ns(Sint32 device, Sint32 func, const void *buf,
                            Sint32 size);
/* add port's reset pattern to the frame being built, and return 0. the call
 * takes no semaphore */
Sint32 mpdrv_set_hreset(Sint32 port);

#endif
