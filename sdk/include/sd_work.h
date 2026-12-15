/* the sound library's internals: the records it works in, and the calls
 * beneath sg_sd.h's. sg_sd.h's three rules for a call's result hold for
 * these calls too */
#ifndef SD_WORK_H
#define SD_WORK_H
#include <sg_chain.h>
#include <sg_sd.h>
#include <sg_syg2.h>
#include <sg_xpt.h>

/* the qualifier of a field or a global that the library's calls share with
 * an interrupt handler. in the GCC port it is volatile, so a loop that waits
 * on one reads it again each time. in the original it is empty, as its bytes
 * need */
#ifdef NONMATCHING
#define SD_VOLATILE volatile
#else
#define SD_VOLATILE
#endif

/* a command for the sound driver, as a call builds it. sd_driver_cmd is
 * what the driver gets of it */
struct sd_host_cmd {
    Uint32 cmd;
    Uint8 prm[16];
};
/* the byte that command.prm[n] names */
#define SD_HOST_CMD_PRM(command, n)                                            \
    (((Uint8 *)&(command))[sizeof((command).cmd) + (n)])
/* the long that command.cmd names */
#define SD_HOST_CMD_NO(command) (*(Uint32 *)&(command))

/* an entry of the library's queue of commands. sdHostCmdSet fills one:
 * valid becomes TRUE, and time takes syTmrGetCount's count.
 * sdHostCmdPrimBufSet sets valid FALSE once the command is in the batch */
struct sd_host_cmd_entry {
    Bool valid;
    Uint32 time;
    struct sd_host_cmd cmd;
    Uint8 unk_1c[4];
};
/* how many entries the library's queue of commands has */
#define SD_HOST_CMD_QUEUE_NUM 256
/* the most commands one sdHostCmd2ndBufSend moves to the batch: as many as
 * the batch holds */
#define SD_HOST_CMD_SEND_MAX 32

/* a command as the sound driver reads it. it holds the low byte of a
 * sd_host_cmd's cmd, and the first 14 bytes of its prm */
struct sd_driver_cmd {
    Uint8 cmd;
    Uint8 unk_01;
    Uint8 prm[14];
};
/* the most commands the batch holds */
#define SD_BATCH_MAX 32

/* the commands on their way to the sound driver. sdHostCmdSet queues a
 * command. sdHostCmd2ndBufSend moves the oldest queued commands to the
 * batch, and one transfer carries the batch to sound memory.
 *
 * the batch is batch_num commands at batch. the queue is a ring: queue
 * points to queue_max entries, and queue_num of them hold a command.
 * sdHostCmdSet fills entry queue_write, and sdHostCmd2ndBufSend takes
 * entry queue_read */
struct sd_host_cmd_buf {
    struct sd_driver_cmd *batch;
    Sint32 batch_num;
    struct sd_host_cmd_entry *queue;
    Sint32 queue_max;
    Sint32 queue_num;
    Sint32 queue_write;
    Sint32 queue_read;
    /* a send sets it TRUE as it starts. once the library is started, only
     * sdHostCmdPrimBufFlushCallback sets it FALSE, at the end of a batch's
     * transfer. no send starts while it is TRUE */
    SD_VOLATILE Bool sending;
};

/* each command's number, as the driver knows it */
#define SD_HOST_CMD_MIDI_PLAY 0x01
#define SD_HOST_CMD_MIDI_STOP 0x02
#define SD_HOST_CMD_MIDI_PAUSE 0x03
#define SD_HOST_CMD_MIDI_CONTINUE 0x04
#define SD_HOST_CMD_MIDI_VOL 0x05
#define SD_HOST_CMD_MIDI_PAN 0x06
#define SD_HOST_CMD_MIDI_SPEED 0x07
#define SD_HOST_CMD_MIDI_PITCH 0x08
#define SD_HOST_CMD_MIDI_SET_FX_LEV 0x0a
#define SD_HOST_CMD_MIDI_RESET_PRM 0x0e
#define SD_HOST_CMD_SHOT_PLAY 0x11
#define SD_HOST_CMD_SHOT_STOP 0x12
#define SD_HOST_CMD_SHOT_VOL 0x15
#define SD_HOST_CMD_SHOT_PAN 0x16
#define SD_HOST_CMD_SHOT_PITCH 0x18
#define SD_HOST_CMD_SHOT_SET_FX_LEV 0x1a
#define SD_HOST_CMD_SHOT_RESET_PRM 0x1e
#define SD_HOST_CMD_PSTM_PLAY 0x21
#define SD_HOST_CMD_PSTM_STOP 0x22
#define SD_HOST_CMD_PSTM_VOL 0x25
#define SD_HOST_CMD_PSTM_PAN 0x26
#define SD_HOST_CMD_PSTM_PITCH 0x28
#define SD_HOST_CMD_PSTM_FX_CH 0x29
#define SD_HOST_CMD_PSTM_DRCT_LEV 0x2b
#define SD_HOST_CMD_PSTM_RESET_PRM 0x2e
#define SD_HOST_CMD_SND_STOP_ALL 0x80
#define SD_HOST_CMD_SET_MASTER_VOL 0x81
#define SD_HOST_CMD_SET_FX_OUT 0x82
#define SD_HOST_CMD_SET_FX_PRG 0x84
#define SD_HOST_CMD_CLEAR_FX_PRG 0x85
#define SD_HOST_CMD_MIDI_SEND_MES 0x86
#define SD_HOST_CMD_SET_PAN_MODE 0x8a
#define SD_HOST_CMD_SET_SLOT_MAX 0x8d
#define SD_HOST_CMD_DRV_FINISH 0x8f

/* the most slots sdSysSetSlotMax gives the three kinds of port in all. the
 * driver keeps a status for each */
#define SD_SLOT_NUM 64
/* the highest priority sdMidiPlay and sdShotPlay take. a play command's
 * parameter 3 holds the priority in its high five bits, shifted up by
 * SD_PRIORITY_SHIFT */
#define SD_MIDI_PRIORITY_MAX 31
#define SD_SHOT_PRIORITY_MAX 31
#define SD_PRIORITY_SHIFT 3

/* nothing in the library uses it */
#define SD_PORT_ALL 255
/* a port's kind, which its record holds as four characters */
#define SD_PORT_KIND_GLOBAL SDD_CHAR32('G', 'L', 'B', 'L')
#define SD_PORT_KIND_GDDA SDD_CHAR32('G', 'D', 'D', 'A')
#define SD_PORT_KIND_MIDI SDD_CHAR32('M', 'I', 'D', 'I')
#define SD_PORT_KIND_SHOT SDD_CHAR32('S', 'H', 'O', 'T')
#define SD_PORT_KIND_PSTM SDD_CHAR32('P', 'S', 'T', 'M')

/* the driver takes a vol, pan, fx_lev or drct_lev as one byte, and a pitch
 * as two. a command and the driver's status each hold the signed value plus
 * its bias */
#define SD_LEVEL_BIAS 0x80
#define SD_PITCH_BIAS 0x8000

/* what every port's record opens with: the port's number within its kind.
 * a port's handle is the address of its record */
struct sd_port_head {
    Sint8 port;
    Uint8 unk_01;
};

/* a fading level's fixed point: a record holds SD_LEVEL_UNIT times the
 * level its call takes */
#define SD_LEVEL_UNIT 256
/* one set of a port's levels, a level to each field. sd_port has three
 * sets: target, cur and step. in those, vol, pan, pitch and speed each hold
 * SD_LEVEL_UNIT times a level. fx_lev holds the level itself */
struct sd_port_levels {
    Sint32 vol;
    Sint32 pan;
    Sint32 fx_ch;
    Sint32 unk_0c;
    Sint32 fx_lev;
    Sint32 drct_lev;
    Sint32 pitch;
    Sint32 speed;
};

/* a port's record, the same for every kind. target holds the levels last
 * asked for, and cur the levels the port has reached. step holds what the
 * kind's server adds to cur at each vertical blank. a step of 0 means no
 * fade */
struct sd_port {
    struct sd_port_head head;
    struct sd_port_levels target;
    struct sd_port_levels cur;
    struct sd_port_levels step;
    Uint32 kind; /* one of the SD_PORT_KIND_ constants */
    /* sdModuleOpenPort sets it to 0, and nothing sets it after. sdMidiStop and
     * sdShotStop send 0 as their command's parameter 1 while it is 0, and 1
     * otherwise */
    Sint32 unk_68;
    /* TRUE while the port is open: sdModuleOpenPort sets it TRUE, and
     * sdModuleClosePort FALSE. every test of it is against TRUE, so any other
     * value counts as not open */
    Uint32 opened;
};

/* the most bytes of its ring buffer that a stream's channel uses, by the
 * format of its samples. a smaller ring buffer is used whole */
#define SD_PSTM_RING_MAX_8BIT 0xf000
#define SD_PSTM_RING_MAX_16BIT 0x1f000
#define SD_PSTM_RING_MAX_ADPCM 0x7000
/* the base pan that puts a channel in the middle. sdPstmOpenPort gives it
 * to every channel */
#define SD_PSTM_BASE_PAN_CENTER 64
/* how far right sdPstmSetBasePrm shifts a filter level before it keeps it */
#define SD_PSTM_FILTER_LEV_SHIFT 2
/* what slot_no, ring_bank and pstm_slot_port hold for no slot, no bank and
 * no port */
#define SD_PSTM_NONE (-1)

/* how many one-shot ports and how many stream ports the library has */
#define SD_SHOT_PORT_NUM 64
#define SD_PSTM_PORT_NUM 16
/* how many ports of every kind: the MIDI, one-shot and stream ports, a
 * global one and a GDDA one */
#define SD_PORT_NUM                                                            \
    (2 + SDD_MIDI_PORT_NUM + SD_SHOT_PORT_NUM + SD_PSTM_PORT_NUM)
/* every port's record. all holds them in one array, and by_kind names each
 * kind's part of it */
union sd_module_refs {
    struct sd_port all[SD_PORT_NUM];
    struct {
        struct sd_port global;
        struct sd_port gdda;
        struct sd_port midi[SDD_MIDI_PORT_NUM];
        struct sd_port shot[SD_SHOT_PORT_NUM];
        struct sd_port pstm[SD_PSTM_PORT_NUM];
    } by_kind;
};

/* what the library keeps for a stream port beside its sd_port: stream port
 * n's is pstm_ext[n]. a stream port has up to SDD_PSTM_PORT_SLOT_NUM
 * channels. each channel plays in one slot, from a ring buffer of its own
 * in sound memory. target, cur and step hold each channel's levels, as
 * sd_port's hold a port's */
struct sd_pstm_port_ext {
    Uint32 kind; /* SD_PORT_KIND_PSTM */
    Uint32 port; /* the port's number among the stream ports */
    /* how many slots the port took when it was opened */
    Sint8 slot_max;
    /* how many channels the port plays, counted from channel 0.
     * sdPstmSetUseSlotNum sets it, up to slot_max */
    Sint8 slot_num;
    Uint8 unk_00a[2];
    /* the levels each channel starts with, each as sdPstmSetBasePrm took
     * it */
    struct sd_port_levels base[SDD_PSTM_PORT_SLOT_NUM];
    struct sd_port_levels target[SDD_PSTM_PORT_SLOT_NUM];
    struct sd_port_levels cur[SDD_PSTM_PORT_SLOT_NUM];
    struct sd_port_levels step[SDD_PSTM_PORT_SLOT_NUM];
    /* the filter level each channel starts with. sdPstmSetBasePrm stores
     * the level it takes shifted right by SD_PSTM_FILTER_LEV_SHIFT, or
     * SDD_PSTM_PORT_SLOT_FILTER_THROUGH as it is */
    Sint16 base_filter_lev[SDD_PSTM_PORT_SLOT_NUM];
    /* the filter Q each channel starts with */
    Sint8 base_filter_q[SDD_PSTM_PORT_SLOT_NUM];
    /* each channel's ring buffer: its bank number among those of
     * SDE_DATA_TYPE_PSTM_RING_BUF, or SD_PSTM_NONE for none */
    Sint8 ring_bank[SDD_PSTM_PORT_SLOT_NUM];
    /* each channel's slot number, or SD_PSTM_NONE for none */
    Sint8 slot_no[SDD_PSTM_PORT_SLOT_NUM];
    /* the format sdPstmPlay last took. sdPstmOpenPort sets it to
     * SDE_PCM_TYPE_16BIT_LINEAR */
    SDE_PCM_TYPE pcm_type;
    Sint32 freq; /* the sample rate sdPstmPlay last took, in hertz */
    /* TRUE for a channel that sdPstmPlay hasn't started since the port was
     * opened or stopped */
    Sint32 unplayed[SDD_PSTM_PORT_SLOT_NUM];
    /* where in its ring buffer each channel's next transfer goes, in
     * bytes */
    Sint32 transfer_adr[SDD_PSTM_PORT_SLOT_NUM];
    /* how many times each channel's transfers have reached its ring
     * buffer's end */
    Sint32 transfer_wraps[SDD_PSTM_PORT_SLOT_NUM];
    /* the on_mem fields describe a stream that sdPstmOnMemServer feeds
     * from blocks in main memory. no call of the library sets on_mem TRUE */
    SDE_PCM_TYPE on_mem_pcm_type; /* the stream's format */
    Sint32 on_mem_pcm_freq; /* its sample rate, in hertz */
    /* TRUE while sdPstmPlay is still to be called for the stream */
    Bool on_mem_play_req;
    /* TRUE while the port plays such a stream */
    Bool on_mem;
    /* how many bytes one transfer carries to each channel */
    Sint32 on_mem_transfer_size;
    /* TRUE for a stream that starts over at its data's end */
    Bool on_mem_loop;
    Sint32 unk_270[SDD_PSTM_PORT_SLOT_NUM];
    /* for each channel, how many bytes of its data have been carried */
    Sint32 on_mem_transfer_ofs[SDD_PSTM_PORT_SLOT_NUM];
    /* for each channel, the block that holds its data */
    SDMEMBLK on_mem_blk[SDD_PSTM_PORT_SLOT_NUM];
};

/* a block's record, which its handle addresses */
struct sd_memblk {
    /* SD_MEMBLK_MADE from sdMemBlkCreate until sdMemBlkDestroy, and
     * SD_MEMBLK_FREE otherwise */
    Uint32 tag;
    SD_VOLATILE SDE_MEMBLK_STAT stat;
    /* FALSE from a transfer's start. sdMemBlkExecuteCallback sets it TRUE
     * for a block whose callback is SDD_MEMBLK_SYNC_FUNC. the library never
     * reads it */
    SD_VOLATILE Bool ended;
    /* the next four hold what sdMemBlkSetPrm was given: the bytes, their
     * count, the callback and its argument */
    const void *set_ptr;
    Sint32 set_size;
    SD_MEMBLK_CALLBACK_FUNC set_callback;
    const void *set_arg;
    /* the four after hold the same things as the block's transfer uses
     * them. sdMemBlkSetPrm sets both alike, and sdMemBlkSetRealUsePrm these
     * alone */
    void *ptr;
    Sint32 size;
    SD_MEMBLK_CALLBACK_FUNC callback;
    void *arg;
    /* when the block's last DMA started: syTmrGetCount's count, in
     * microseconds. SD_MEMBLK_NO_START until its first */
    Uint32 start_time;
    /* when the block's last transfer ended, by the same count. 0 until its
     * first */
    Uint32 end_time;
    Uint32 unk_34[3];
};
/* the start_time of a block that no DMA has carried */
#define SD_MEMBLK_NO_START 0xffffffff
/* tag's two values: a made block's, and a free record's */
#define SD_MEMBLK_MADE SDD_CHAR32('M', 'B', 'L', 'K')
#define SD_MEMBLK_FREE SDD_CHAR32('m', 'b', 'l', 'k')

/* a block that waits for its transfer, and where in sound memory it goes */
struct sd_memblk_queue_entry {
    SDMEMBLK blk;
    void *dst;
};
/* the blocks that wait for their transfer: a ring of max entries at
 * entries, num of them waiting. sdMemBlkQueuePush fills entry write, and
 * sdMemBlkQueuePop takes entry read */
struct sd_memblk_queue {
    struct sd_memblk_queue_entry *entries;
    Sint32 max;
    Sint32 write;
    Sint32 read;
    Sint32 num;
};

/* the sound driver's record of a MIDI port, in sound memory. vol, pan,
 * fx_lev and drct_lev each hold the value plus SD_LEVEL_BIAS. pitch and
 * speed each hold the value plus its bias in their low 16 bits */
struct sd_snd_midi_status {
    Uint8 flg; /* the port's SDD_PORT_FLG_ bits, as the driver sets them */
    Uint8 unk_01;
    Uint16 err; /* the port's SDD_PORT_ERR_ bits */
    Sint8 vol;
    Uint8 unk_05;
    Sint8 pan;
    Uint8 unk_07[2];
    Sint8 fx_lev;
    Uint8 unk_0a;
    Sint8 drct_lev;
    Uint8 unk_0c[4];
    Sint32 pitch;
    Sint32 speed;
    Uint8 unk_18[4];
    Sint32 cur_adr;
    Uint32 total_beat_time;
    Uint8 unk_24[28];
};
/* the driver's record of a one-shot port, whose fields mean what a MIDI
 * port's do. its four levels each lie one byte later */
struct sd_snd_shot_status {
    Uint8 flg;
    Uint8 unk_01;
    Uint16 err;
    Uint8 unk_04;
    Sint8 vol;
    Uint8 unk_06;
    Sint8 pan;
    Uint8 unk_08[2];
    Sint8 fx_lev;
    Uint8 unk_0b;
    Sint8 drct_lev;
    Uint8 unk_0d[3];
    Sint32 pitch;
    Uint8 unk_14[12];
    Uint32 total_smp_frame;
    Uint8 unk_24[28];
};
/* the sound driver's record of a slot, in sound memory */
struct sd_snd_slot_status {
    Uint8 flg; /* the SDD_PORT_FLG_ bits of what plays in the slot */
    Uint8 unk_01;
    Uint16 err;
    Uint8 unk_04;
    Sint8 vol;
    Uint8 unk_06;
    Sint8 pan;
    Uint8 unk_08[2];
    Sint8 fx_lev;
    Uint8 unk_0b;
    Sint8 drct_lev;
    Uint8 unk_0d[3];
    Sint32 pitch;
    Uint8 unk_14[8];
    /* how many samples into its ring buffer a stream's channel plays */
    Sint32 cur_adr;
    Uint32 total_smp_frame;
    Uint8 unk_24[28];
};
/* the driver's status of every MIDI port, one-shot port and slot, which
 * snd_stat_adr addresses in sound memory */
struct sd_snd_status {
    struct sd_snd_midi_status midi[SDD_MIDI_PORT_NUM];
    struct sd_snd_shot_status shot[SD_SHOT_PORT_NUM];
    struct sd_snd_slot_status slot[SD_SLOT_NUM];
};
/* where in sound memory the driver's record of handle's MIDI port lies, and
 * of handle's one-shot port. the macros give that address a pointer's type
 * only so that a field's address can be taken. nothing reads through it */
#define SD_SND_MIDI_STATUS(handle)                                             \
    (&((struct sd_snd_status *)sdgWrkPtr->snd_stat_adr)                        \
          ->midi[((struct sd_port_head *)(handle))->port])
#define SD_SND_SHOT_STATUS(handle)                                             \
    (&((struct sd_snd_status *)sdgWrkPtr->snd_stat_adr)                        \
          ->shot[((struct sd_port_head *)(handle))->port])

/* what sdShotGetStat gathers, a call for each field. each stores what the
 * sdMidiGet call of its name stores, from the one-shot port's status. each
 * returns SDE_ERR_PTR_NULL for a null place to store */
SDE_ERR sdShotGetErr(SDSHOT handle, Uint32 *err);
SDE_ERR sdShotGetFlg(SDSHOT handle, Uint32 *flg);
/* @bug sdShotGetVol doesn't test vol for null, where sdMidiGetVol does */
SDE_ERR sdShotGetVol(SDSHOT handle, Sint8 *vol);
SDE_ERR sdShotGetPan(SDSHOT handle, Sint8 *pan);
SDE_ERR sdShotGetPitch(SDSHOT handle, Sint16 *pitch);
SDE_ERR sdShotGetDrctLev(SDSHOT handle, Sint8 *drct_lev);
SDE_ERR sdShotGetFxLev(SDSHOT handle, Sint8 *fx_lev);

/* the driver's record of the slot numbered number: an address in sound
 * memory, as SD_SND_MIDI_STATUS gives */
#define SD_SND_SLOT_STATUS(number)                                             \
    (&((struct sd_snd_status *)sdgWrkPtr->snd_stat_adr)->slot[number])
/* a speed's bias in two bytes, as SD_PITCH_BIAS is a pitch's. the speed
 * command carries SD_SPEED_SCALE times the speed, plus the bias */
#define SD_SPEED_BIAS 0x8000
#define SD_SPEED_SCALE 4

/* the driver's information, which lies SD_DRV_INFO_AT bytes into the driver
 * in sound memory. it gives the driver's version, six addresses in sound
 * memory, and stat */
struct sd_drv_info {
    Uint8 ver_major;
    Uint8 ver_minor;
    Uint8 ver_local;
    Uint8 unk_03[0x9d];
    Sint32 tool_if_adr;
    Sint32 snd_stat_adr;
    Sint32 stat_adr;
    Sint32 data_map_adr;
    Sint32 host_cmd_adr;
    Sint32 cmd_history_adr;
    Uint8 unk_b8[0x20];
    /* SD_DRV_STAT_EXEC once the driver runs, and SD_DRV_STAT_FINISHED once
     * it has finished */
    Uint32 stat;
};
#define SD_DRV_INFO_AT 0x20
#define SD_DRV_STAT_EXEC SDD_CHAR32('E', 'X', 'E', 'C')
#define SD_DRV_STAT_FINISHED 0xffffffff
/* the address in sound memory of member, in the driver's information at
 * address */
#define SD_DRV_INFO_ADR(address, member)                                       \
    ((Sint32)(&((struct sd_drv_info *)(address))->member))
/* where the count sdDrvGetExecuteCounter reads lies, in bytes past
 * stat_adr */
#define SD_DRV_COUNTER_AT 0x18
/* the long sdSndMemClear fills sound memory with */
#define SD_SND_MEM_FILL SDD_CHAR32('D', 'M', 'P', 'D')
/* the slots sdSysWrkInit and sdDrvGetInfo give each kind of port */
#define SD_MIDI_SLOT_DEFAULT 48
#define SD_SHOT_SLOT_DEFAULT 8
#define SD_PSTM_SLOT_DEFAULT 8

/* where a bank is mapped in sound memory, and its size */
struct sd_bank_stat {
    Sint32 adr;
    Sint32 size;
};
/* how many banks a kind with numbered banks has. sdSndMemAllocateBank maps
 * only the first SD_DRM_BANK_MAX drum banks, though sdSndMemGetBankStat
 * reads all SD_BANK_MAX. each of the three effect kinds has SD_FX_BANK_MAX */
#define SD_BANK_MAX 16
#define SD_DRM_BANK_MAX 2
#define SD_FX_BANK_MAX 1
/* every bank's mapping, by kind. the driver keeps one in sound memory, and
 * the library a copy in its work */
struct sd_bank_map {
    struct sd_bank_stat midi_seq[SD_BANK_MAX];
    struct sd_bank_stat midi_prg[SD_BANK_MAX];
    struct sd_bank_stat shot[SD_BANK_MAX];
    struct sd_bank_stat pstm_ring[SD_BANK_MAX];
    struct sd_bank_stat fx_prg;
    Uint8 unk_208[0x78];
    struct sd_bank_stat fx_out;
    struct sd_bank_stat fx_prg_wrk;
    struct sd_bank_stat midi_drm[SD_BANK_MAX];
};

/* the library's blocks. table points to max records, and made counts those
 * made and not destroyed */
struct sd_memblk_table {
    struct sd_memblk *table;
    Sint32 max;
    Sint32 made;
    /* how many transfers have started, and how many have ended */
    Sint32 transfers_started;
    Sint32 transfers_ended;
    SYG2DMA dma; /* the DMA channel that carries blocks */
    /* the block whose transfer is under way, or null */
    SDMEMBLK SD_VOLATILE in_transfer;
};

/* the library's work, which sdgWrkPtr points to */
struct sd_work {
    union sd_module_refs *modules;
    struct sd_pstm_port_ext *pstm_ext;
    struct sd_host_cmd_buf host_cmd;
    /* the batches sdHostCmdPrimBufFlush has started toward sound memory */
    Sint32 batches_started;
    /* the batches sdHostCmdPrimBufFlushCallback has run for */
    Sint32 batches_ended;
    /* the block that carries a batch to sound memory */
    SDMEMBLK batch_blk;
    /* the slots each kind of port has: sdSysSetSlotMax's counts, or the
     * defaults that sdDrvGetInfo sets */
    Sint8 midi_slot_max;
    Sint8 shot_slot_max;
    Sint8 pstm_slot_max;
    Sint8 unk_037;
    /* how many slots the open one-shot ports have taken, and the open
     * stream ports */
    Sint8 shot_slot_used;
    Sint8 pstm_slot_used;
    /* for each stream slot, the number of the stream port that has taken
     * it, or -1 */
    Sint8 pstm_slot_port[SDD_PSTM_SLOT_NUM];
    Uint8 unk_04a[2];
    struct sd_memblk_table blocks;
    struct sd_memblk_queue blk_queue;
    SDE_MEMBLK_TRANSFER_MODE transfer_mode;
    /* where in sound memory the driver's information lies */
    Sint32 drv_info_adr;
    /* the next six are addresses in sound memory, as sdDrvGetInfo read
     * them from the driver's information. nothing in the library reads
     * tool_if_adr or cmd_history_adr */
    Sint32 tool_if_adr;
    Sint32 snd_stat_adr; /* where the driver's sd_snd_status lies */
    /* where a byte lies that the library sets to 1 once a batch is in sound
     * memory. sdHostCmd2ndBufSend sends nothing until the byte reads 0
     * again */
    Sint32 stat_adr;
    Sint32 data_map_adr;
    /* where a batch is carried to */
    Sint32 host_cmd_adr;
    Sint32 cmd_history_adr;
    /* where in sound memory the driver lies. sdSysWrkInit sets it to 0, the
     * address sdDrvInit copies the driver to */
    Sint32 drv_adr;
    /* the sound driver's version, as sdDrvGetInfo read it */
    Uint8 ver_major;
    Uint8 ver_minor;
    Uint8 ver_local;
    Uint8 ver_end; /* sdDrvGetInfo sets it to 0 */
    /* the library's copy of the driver's bank map, which data_map_adr
     * addresses in sound memory */
    struct sd_bank_map bank_map;
    Uint8 unk_3b4[0x78];
    /* the handles of two blocks sdSysWrkInit makes. sdMultiUnitDownload
     * carries each bank's data with the first */
    SDMEMBLK unit_blk;
    SDMEMBLK unk_430;
    /* what syChainAddHandler returned for sdSysVsyncServer. sdSysFinish
     * deletes the handler by it */
    SYCHAIN vsync_chain;
    /* sdSysErrTrap calls it with each failure, unless it is null */
    SD_ERR_CALLBACK_FUNC err_callback;
};
/* the library's work, or null while the library isn't started */
extern struct sd_work *sdgWrkPtr;
/* TRUE while the driver runs: from sdDrvInit's release of the sound
 * processor until sdDrvFinish has stopped the driver. sdSysFinish sets it
 * FALSE too */
extern SD_VOLATILE Bool sdgExistSndDrv;
/* what sdSysErrTrap last took: func and result, as the error callback gets
 * them */
extern void *sdgErrApi;
extern SDE_ERR sdgErrResult;
/* the buf of the last sdHostCmdPrimBufInit: the batch's commands. nothing
 * reads it */
extern void *sdgPrimBufPtr;
/* the G2 library's result for the library's last copy or DMA */
extern SYE_G2_ERR sdgG2LibResult;
/* the library's name, version and build time */
extern const char *const sdgBuild;

/* the library's own memory. sdSysWrkInit puts the work in sdgGlobalWrk and
 * the batch in sdgHostCmdPrimBuf. each starts at its array's first multiple
 * of SD_BUFFER_ALIGN, which the array's extra bytes allow for */
#define SD_BUFFER_ALIGN 32
/* the byte the library fills a record with before it sets the record's
 * fields. sdSysFinish fills the work with it too */
#define SD_WORK_FILL 0xff
extern union sd_module_refs sdgModuleRef;
extern struct sd_pstm_port_ext sdgPstmPortExtRef[SD_PSTM_PORT_NUM];
extern Uint8 sdgGlobalWrk[sizeof(struct sd_work) + SD_BUFFER_ALIGN];
extern struct sd_memblk sdgMemBlk[SDD_MEMBLK_HANDLE_NUM];
extern struct sd_memblk_queue_entry sdgMemBlkQueue[SDD_MEMBLK_QUEUE_NUM];
extern Uint8 sdgHostCmdPrimBuf[(SD_BATCH_MAX * sizeof(struct sd_driver_cmd)) +
                               SD_BUFFER_ALIGN];
extern struct sd_host_cmd_entry sdgHostCmd2ndBuf[SD_HOST_CMD_QUEUE_NUM];
extern Uint8 sdgPstmLinearMute[0x1000];
extern Uint8 sdgPstmAdpcmMute[0x1000];
/* the work's blocks, once sdMemBlkInit has run */
extern struct sd_memblk_table *sdgMemBlkDbPtr;
/* the queue's entries, how many they are, and the work's queue, once
 * sdMemBlkQueueInit has run */
extern struct sd_memblk_queue_entry *sdgMemBlkQueueBufPtr;
extern Sint32 sdgMemBlkQueueBufNum;
extern struct sd_memblk_queue *sdgMemBlkQueueDbPtr;

/* sound memory, which the library reaches over the G2 bus: its size in
 * bytes, and the bus address of its first byte */
#define SD_SND_MEM_SIZE 0x200000
#define SD_SND_MEM_BASE 0xa0800000
/* the bits of an address that pick a byte within a long. an address with
 * either set isn't a long's. a size with either set isn't a whole number of
 * longs */
#define SD_SND_MEM_BYTE_BITS 3
/* a long of sound memory, and its parts by their place in it. bytes[n] is
 * the byte n bytes in, and halves[n] the two bytes 2n bytes in */
union sd_snd_mem_long {
    Uint32 whole;
    Uint16 halves[2];
    Uint8 bytes[4];
};

/* lay out the library's work in sdgGlobalWrk, and start each part of it.
 * it sets the transfer mode to DMA and the error callback to none. it gives
 * each kind of port its default slots. the values of its three parameters
 * are unread: every size is the library's own. it returns SDE_ERR_NOTHING,
 * whatever the calls it makes return */
SDE_ERR sdSysWrkInit(Sint32 mem_blk_handle_max, Sint32 mem_blk_queue_max,
                     Sint32 second_host_cmd_max);
/* fill every port's record with SD_WORK_FILL, then give each its kind and
 * its number, and mark it not open. it writes through sdgWrkPtr untested,
 * and returns SDE_ERR_NOTHING */
/* @bug the last stream port's record isn't marked: its opened stays all
 * ones. that port still counts as not open, since every test of opened is
 * against TRUE */
SDE_ERR sdModuleRefInit(void);
/* give the queue of waiting blocks the num entries at queue, all empty.
 * sdMemBlkDestroy reads SDD_MEMBLK_QUEUE_NUM entries whatever num is, so
 * queue must hold that many. every interrupt is masked while it runs */
SDE_ERR sdMemBlkQueueInit(struct sd_memblk_queue_entry *queue, Sint32 num);
/* the sound chip's register that holds the sound processor in reset while
 * its SD_ARM_RESET bit is set */
#define SD_ARM_RESET_REG ((void *)0xa0702c00)
#define SD_ARM_RESET 1
/* hold the sound processor in reset, and release it. each masks every
 * interrupt while it runs, and returns 0 */
int sdArm7ResetKeep(void);
int sdArm7ResetRel(void);
/* hold the sound processor in reset and fill sound memory with
 * SD_SND_MEM_FILL. it returns 0 */
int sdSndMemClear(void);
/* read the driver's version and its six addresses into the work, from the
 * driver's information in sound memory. it also sets the work's slots for
 * each kind of port to the defaults, with no command */
SDE_ERR sdDrvGetInfo(void);
/* stop the sound driver. it waits until no block waits for its transfer.
 * it then stops every sound and clears the effect program. it sends what
 * is queued, then the command to finish, and waits until the driver's stat
 * is SD_DRV_STAT_FINISHED. no wait has a limit, and every interrupt is
 * masked throughout. where sdDrvCheckExecute fails after the first wait,
 * it returns that failure and stops nothing. where the command to finish
 * isn't queued, it returns that failure, and sdgExistSndDrv stays TRUE */
/* @bug a failed send can leave sending TRUE. the command to finish then
 * never reaches the driver, and the call never returns */
SDE_ERR sdDrvFinish(void);
/* start a stream port's transfers over in the library's record. each of
 * the port's slot_max channels gets unplayed TRUE, transfer_adr 0 and
 * transfer_wraps 0. a port whose on_mem is TRUE gets sdPstmOnMemStop
 * first */
/* @bug sdPstmStopWrk reports a failure to sdSysErrTrap as sdPstmStop's, not
 * its own */
SDE_ERR sdPstmStopWrk(SDPSTM handle);
/* zero the target, cur and step levels of channel target_slot, or of every
 * channel with SDD_PSTM_PORT_SLOT_ALL. any other target_slot outside the
 * SDD_PSTM_PORT_SLOT_NUM channels zeroes nothing, with no failure */
SDE_ERR sdPstmResetPrmWrk(SDPSTM handle, Sint32 target_slot);
/* set the port's on_mem FALSE, and on_mem_transfer_ofs to 0 for each
 * channel the port plays. it queues no command */
SDE_ERR sdPstmOnMemStop(SDPSTM handle);
/* store the base note and the fine tune the play command carries for
 * samples at freq hertz. the exact note is 60 at 44100 hertz, and rises 12
 * each time freq halves. *base_note is the exact note rounded to a whole
 * one. *fine is the rounded note less the exact one, in 256ths of a note.
 * it returns 0 */
Sint32 sdPstmCalcHzToBaseNote(Float freq, Sint8 *base_note, Sint8 *fine);

/* queue a copy of *cmd for the sound driver, with syTmrGetCount's count.
 * every interrupt is masked while it runs. it returns
 * SDE_ERR_HOST_CMD_BUF_NO_ENOUGH for a queue that holds
 * SD_HOST_CMD_QUEUE_NUM commands */
SDE_ERR sdHostCmdSet(struct sd_host_cmd *cmd);
/* call sdHostCmd2ndBufSend if the library is started, the driver runs and
 * a command is queued. every interrupt is masked while it runs. it returns
 * SDE_ERR_NOTHING, whatever the send returns */
SDE_ERR sdHostCmdServer(void);
/* give the queue the num entries at buf, all empty. the queue's indexes
 * wrap at num, but sdHostCmdSet calls it full only at
 * SD_HOST_CMD_QUEUE_NUM. a smaller num lets sdHostCmdSet overwrite commands
 * not yet sent */
SDE_ERR sdHostCmd2ndBufInit(struct sd_host_cmd_entry *buf, const Sint32 num);
/* move up to SD_HOST_CMD_SEND_MAX queued commands to the batch, oldest
 * first, then call sdHostCmdPrimBufFlush. every interrupt is masked while
 * it runs. it returns SDE_ERR_DRV_BUSY, and moves nothing, while sending is
 * TRUE or the byte at stat_adr isn't 0. it returns SDE_ERR_NOTHING at once
 * for a queue_max of 0 */
/* @bug past those tests, a send that fails or finds no command queued
 * starts no transfer. sending then stays TRUE */
SDE_ERR sdHostCmd2ndBufSend(void);

/* give the batch the SD_BATCH_MAX commands at buf, all empty, and make the
 * block that carries it. every interrupt is masked while it runs. it
 * returns sdMemBlkCreate's result */
SDE_ERR sdHostCmdPrimBufInit(void *buf);
/* move entry's command to the batch, and mark entry empty. it returns
 * SDE_ERR_HOST_CMD_BUF_NO_ENOUGH, and moves nothing, for a batch that
 * holds SD_BATCH_MAX commands. it reads sdgWrkPtr untested */
SDE_ERR sdHostCmdPrimBufSet(struct sd_host_cmd_entry *entry);
/* start the batch's transfer to host_cmd_adr of sound memory, with
 * sdHostCmdPrimBufFlushCallback to follow it. an odd count of commands is
 * raised by one first, which adds a command numbered 0. the batch is then
 * a multiple of 32 bytes, as sdMemBlkDmaTransfer requires. for an empty
 * batch, sdHostCmdPrimBufFlush starts nothing and returns SDE_ERR_NOTHING.
 * otherwise it returns sdMemBlkSetPrm's failure, or sdMemBlkTransfer's
 * result. it reads sdgWrkPtr untested */
SDE_ERR sdHostCmdPrimBufFlush(void);
/* what the batch's block calls at its transfer's end. it writes 1 to the
 * byte at stat_adr, then empties the batch and sets sending FALSE. every
 * interrupt is masked while it runs. first_arg is unread, and sdgWrkPtr is
 * read untested */
void sdHostCmdPrimBufFlushCallback(void *first_arg);

/* the eight calls from here read and write sound memory at address, a byte
 * offset into it. none tests that the library is started, and none calls
 * sdSysErrTrap. the four for a long return SDE_ERR_SND_MEM_ADR_ERR for an
 * address that isn't a multiple of 4. for any other they return
 * SDE_ERR_NOTHING. the other four read the long that holds address, and
 * return SDE_ERR_NOTHING. sdSndMemWriteUint8 writes that whole long back.
 *
 * each call does nothing for an address of SD_SND_MEM_SIZE or more. it
 * returns as for an address below that */
/* @bug the test against SD_SND_MEM_SIZE is signed, so a negative address
 * reaches below sound memory. in the GCC port the long calls and
 * sdSndMemReadUint16 compare address unsigned, and do nothing for a negative
 * one. sdSndMemReadUint8 and sdSndMemReadSint8 still pass a negative address
 * there. each then stores a byte of a long it hasn't read */
SDE_ERR sdSndMemReadUint32(Sint32 address, Uint32 *value);
SDE_ERR sdSndMemReadSint32(Sint32 address, Sint32 *value);
SDE_ERR sdSndMemReadUint16(Sint32 address, Uint16 *value);
SDE_ERR sdSndMemReadUint8(Sint32 address, Uint8 *value);
SDE_ERR sdSndMemReadSint8(Sint32 address, Sint8 *value);
SDE_ERR sdSndMemWriteUint32(Sint32 address, Uint32 value);
SDE_ERR sdSndMemWriteSint32(Sint32 address, Sint32 value);
SDE_ERR sdSndMemWriteUint8(Sint32 address, Uint8 value);

/* give the library the num block records at blk, all free, and open the
 * blocks' DMA channel. sdMemBlkCreate reads SDD_MEMBLK_HANDLE_NUM records
 * whatever num is, so blk must hold that many. every interrupt is masked
 * while it runs */
SDE_ERR sdMemBlkInit(struct sd_memblk *blk, Sint32 num);
/* copy the block's bytes to dst, an address in sound memory held as a
 * pointer. the block is the one in transfer until
 * sdMemBlkEndTransferHandller, which the copy calls at its end. a copy that
 * sdMoveWrkMemToSndMem refuses calls nothing, and the block stays the one
 * in transfer. every interrupt is masked while it runs. it returns
 * sdMemBlkCheck's failure, or sdMoveWrkMemToSndMem's result */
SDE_ERR sdMemBlkCpuTransfer(SDMEMBLK handle, void *dst);
/* start the DMA that carries the block's bytes to dst_adr of sound memory.
 * the block is the one in transfer until sdMemBlkEndTransferHandller, which
 * the DMA's end calls. every interrupt is masked while it runs. it returns
 * sdMemBlkCheck's failure. it returns SDE_ERR_PRM_ILLEGAL_VALUE, and starts
 * nothing, for a size that isn't a multiple of 32. it counts a failure of
 * the G2 library and doesn't return it */
SDE_ERR sdMemBlkDmaTransfer(SDMEMBLK handle, Sint32 dst_adr);
/* what a block's transfer calls at its end, with the block's handle as
 * first_arg. it marks the transfer finished and calls
 * sdMemBlkExecuteCallback for the block. it then starts the transfer of the
 * block that has waited longest, if one waits. for a block already marked
 * finished it does nothing. every interrupt is masked while it runs */
void sdMemBlkEndTransferHandller(void *first_arg);
/* call the G2 library's handler for a DMA's end, in place of the interrupt
 * that calls it. it calls it only for a caller that has every interrupt
 * masked, where that interrupt can't arrive. it also calls it only while
 * the DMA channel is idle and a block is still in transfer. otherwise it
 * does nothing. it returns SDE_ERR_NOTHING, and reads sdgWrkPtr untested */
SDE_ERR sdMemBlkServer(void);
/* store how blocks travel in *transfer_mode, or nothing while the library
 * isn't started. it returns SDE_ERR_NOTHING either way */
SDE_ERR sdMemBlkGetTransferMode(SDE_MEMBLK_TRANSFER_MODE *transfer_mode);

/* copy size bytes from wrk_mem_ptr to snd_mem_adr of sound memory, a long
 * at a time. it then calls func with arg, unless func is null or
 * SDD_MEMBLK_SYNC_FUNC. it stores the G2 library's result in
 * sdgG2LibResult. it returns SDE_ERR_PRM_OVER_RANGE, and copies nothing,
 * for a snd_mem_adr or size outside 0 to SD_SND_MEM_SIZE. it returns the
 * same for a wrk_mem_ptr or size that isn't a multiple of 4. it doesn't
 * test that the library is started */
/* @bug the call doesn't test that the bytes end inside sound memory, so a
 * copy can run past its end */
SDE_ERR sdMoveWrkMemToSndMem(void *wrk_mem_ptr, Sint32 snd_mem_adr, Sint32 size,
                             SD_MEMBLK_CALLBACK_FUNC func, void *arg);
/* copy size bytes from snd_mem_adr of sound memory to wrk_mem_ptr, a long
 * at a time. it stores the G2 library's result in sdgG2LibResult. it
 * returns SDE_ERR_UNKNOW_NUM, and copies nothing, for a wrk_mem_ptr or size
 * that isn't a multiple of 4. it tests nothing else */
SDE_ERR sdMoveSndMemToWrkMem(Sint32 snd_mem_adr, void *wrk_mem_ptr,
                             Sint32 size);

/* the seven setters from here each set one part of the block's record.
 * each returns sdMemBlkCheck's result, and sets nothing unless that is
 * SDE_ERR_NOTHING. none calls sdSysErrTrap itself: sdMemBlkCheck has.
 * sdMemBlkSetStat sets where the block's transfer stands */
SDE_ERR sdMemBlkSetStat(SDMEMBLK handle, SDE_MEMBLK_STAT stat);
/* set what the block's transfer uses: its bytes, their count, or its
 * callback and the callback's argument */
SDE_ERR sdMemBlkSetRealUseAdr(SDMEMBLK handle, void *ptr);
SDE_ERR sdMemBlkSetRealUseSz(SDMEMBLK handle, Sint32 sz);
SDE_ERR sdMemBlkSetRealUseCallback(SDMEMBLK handle,
                                   SD_MEMBLK_CALLBACK_FUNC callback_func,
                                   void *callback_first_arg);
/* set the same parts of the record's copy of what sdMemBlkSetPrm was
 * given */
SDE_ERR sdMemBlkSetUserSetAdr(SDMEMBLK handle, const void *ptr);
SDE_ERR sdMemBlkSetUserSetSz(SDMEMBLK handle, Sint32 sz);
SDE_ERR sdMemBlkSetUserSetCallback(SDMEMBLK handle,
                                   SD_MEMBLK_CALLBACK_FUNC callback_func,
                                   const void *callback_first_arg);

/* set all four parts at once. sdMemBlkSetRealUsePrm sets those the transfer
 * uses, and sdMemBlkSetUserSetPrm the record's copy of what sdMemBlkSetPrm
 * took. each then sets the block's stat to SDE_MEMBLK_STAT_TRANSFER_REMAIN.
 * each returns SDE_ERR_MEMBLK_ALREADY_TRANSFER, and sets nothing, for a
 * block whose transfer is under way */
SDE_ERR sdMemBlkSetRealUsePrm(SDMEMBLK handle, void *ptr, Sint32 sz,
                              SD_MEMBLK_CALLBACK_FUNC callback_func,
                              void *callback_first_arg);
SDE_ERR sdMemBlkSetUserSetPrm(SDMEMBLK handle, const void *ptr, Sint32 sz,
                              SD_MEMBLK_CALLBACK_FUNC callback_func,
                              const void *callback_first_arg);
/* call the block's callback with its argument, unless the callback is
 * null. where the callback is SDD_MEMBLK_SYNC_FUNC it calls nothing and
 * sets the record's ended to TRUE. it returns sdMemBlkCheck's result */
SDE_ERR sdMemBlkExecuteCallback(SDMEMBLK handle);

/* store in *num how many blocks wait for their transfer */
SDE_ERR sdMemBlkQueueGetPushNum(Sint32 *num);
/* add the block to those that wait, bound for dst in sound memory. every
 * interrupt is masked while it runs. it returns sdMemBlkCheck's failure, or
 * SDE_ERR_MEMBLK_QUEUE_NO_ENOUGH for a queue that holds max blocks */
SDE_ERR sdMemBlkQueuePush(SDMEMBLK handle, void *dst);
/* take the block that has waited longest. it stores the block's handle in
 * *handle, and where the block is bound in *dst. every interrupt is masked
 * while it runs. it doesn't test for an empty queue. there it stores what
 * the next entry holds, and num goes below 0 */
SDE_ERR sdMemBlkQueuePop(SDMEMBLK *handle, void **dst);

/* what the library runs at each vertical blank. it does nothing unless the
 * library is started and the driver runs. it sends queued commands on, then
 * calls the MIDI, one-shot and stream servers and sdMemBlkServer. every
 * interrupt is masked while it runs, and arg is unread */
void sdSysVsyncServer(void *arg);
/* the three servers from here each step the fades of their kind's open
 * ports. a server steps vol, pan and pitch, and for a MIDI port speed too.
 * a level whose step isn't 0 gets the step added to its cur. a cur that
 * reaches or passes target becomes target, and its step 0. cur's whole
 * part is its bits above the low eight. where the step changes it, the
 * server queues the level's command with cur / SD_LEVEL_UNIT */
SDE_ERR sdMidiServer(void);
SDE_ERR sdShotServer(void);
/* sdPstmServer first calls sdPstmOnMemServer for each open port, then steps
 * the port's channels. it stops at a failure of that call, and returns it */
SDE_ERR sdPstmServer(void);
/* feed a stream from main memory, for a port whose on_mem is TRUE. the call
 * does nothing for another port, or where channel 0's block fails
 * sdMemBlkCheck. every interrupt is masked while it runs.
 *
 * once channel 0's offset has reached its block's size, the stream is done.
 * the call then sets a looping stream's offsets back to 0, and stops any
 * other stream with sdPstmStop.
 *
 * otherwise each channel the port plays gets the next on_mem_transfer_size
 * bytes of its block. a channel is passed over while its ring buffer lacks
 * the room, or its block is in transfer. a channel's offset advances
 * whether or not its transfer succeeds. the call doesn't test that a block
 * holds that many bytes more. after the channels it calls sdPstmPlay if
 * on_mem_play_req is TRUE, and returns that call's result */
SDE_ERR sdPstmOnMemServer(SDPSTM handle);

/* map the bank numbered bank, of kind type, to size bytes at adr of sound
 * memory. it writes the mapping to the driver's bank map and to the
 * library's copy. it doesn't test that the writes to sound memory worked.
 * it never calls sdSysErrTrap */
SDE_ERR sdSndMemAllocateBank(const SDE_DATA_TYPE type, const Sint8 bank,
                             Sint32 adr, Sint32 size);

/* record a failure. api and err are what the error callback gets as func
 * and result. it stores them in sdgErrApi and sdgErrResult. it then calls
 * the error callback with them, if one is set */
/* @bug sdSysErrTrap reads the callback through sdgWrkPtr untested. that
 * pointer is null where a call reports a library that isn't started */
void sdSysErrTrap(void *api, SDE_ERR err);
/* open a port of kind: SD_PORT_KIND_MIDI, SD_PORT_KIND_SHOT or
 * SD_PORT_KIND_PSTM. it takes the kind's first record that isn't open, and
 * stores its handle in *handle. it zeroes the record's target, cur and
 * step, all but their unk_0c. where every port of the kind is open it
 * stores null and returns SDE_ERR_HANDLE_NO_ENOUGH. for another kind it
 * stores nothing and returns SDE_ERR_UNKNOW_NUM. it tests neither sdgWrkPtr
 * nor handle for null */
SDE_ERR sdModuleOpenPort(SDHANDLE **handle, Sint32 kind);
/* test that port is an open port's record. it returns
 * SDE_ERR_HANDLE_ILLEGAL_VALUE for a pointer of all ones, and for a record
 * whose opened isn't TRUE. it doesn't test that the library is started */
SDE_ERR sdModuleCheckPort(struct sd_port *port);
/* mark port not open, if sdModuleCheckPort passes it. it returns that
 * call's result */
SDE_ERR sdModuleClosePort(struct sd_port *port);
/* the eight calls from here each store one field of the driver's status of
 * a MIDI port. each value is stored without its bias. each returns
 * SDE_ERR_PTR_NULL for a null place to store */
SDE_ERR sdMidiGetVol(SDMIDI handle, Sint8 *vol);
SDE_ERR sdMidiGetPan(SDMIDI handle, Sint8 *pan);
SDE_ERR sdMidiGetFxLev(SDMIDI handle, Sint8 *fx_lev);
/* @bug sdMidiGetDrctLev reports a failure to sdSysErrTrap as
 * sdMidiGetStat's */
SDE_ERR sdMidiGetDrctLev(SDMIDI handle, Sint8 *drct_lev);
/* @bug sdMidiGetPitch returns SDE_ERR_NOTHING even where it has reported a
 * failure to sdSysErrTrap */
SDE_ERR sdMidiGetPitch(SDMIDI handle, Sint16 *pitch);
SDE_ERR sdMidiGetSpeed(SDMIDI handle, Sint16 *speed);
/* the port's SDD_PORT_ERR_ bits. it also returns
 * SDE_ERR_HANDLE_ILLEGAL_VALUE for a handle of all ones, and
 * SDE_ERR_PTR_ILLEGAL_VALUE for such an err */
SDE_ERR sdMidiGetErr(SDMIDI handle, Uint32 *err);
/* the port's SDD_PORT_FLG_ bits, as the driver's status has them but for
 * the four SDD_PORT_FLG_CHG_ bits. each of those is set while the port's
 * step for that level isn't 0, and clear otherwise */
SDE_ERR sdMidiGetFlg(SDMIDI handle, Uint32 *flg);

/* zero every level of port's target, cur and step. sdMidiResetPrm and
 * sdShotResetPrm call them once their command is queued */
SDE_ERR sdMidiResetPrmWrk(struct sd_port *port);
SDE_ERR sdShotResetPrmWrk(struct sd_port *port);
/* store in *step what each step of a fade from cur to target adds. the
 * fade takes fade_time / 16 steps, and the step is target - cur divided by
 * that count */
/* @bug a fade_time from -15 to 15 makes the count of steps 0. the call then
 * divides by 0, or in the GCC port stores a step of 0 */
SDE_ERR sdUtilCalculationFade(Sint32 cur, Sint32 target, Sint32 fade_time,
                              Sint32 *step);
/* queue the command that sets a MIDI port's volume, pan, pitch or speed in
 * the driver. the command carries the value plus its bias. only the low 8
 * bits of vol and pan count, and the low 16 of pitch. the speed command
 * carries SD_SPEED_SCALE times speed, plus SD_SPEED_BIAS. each returns
 * sdHostCmdSet's result */
SDE_ERR sdDrvMidiSetVol(SDMIDI handle, Sint32 vol);
SDE_ERR sdDrvMidiSetPan(SDMIDI handle, Sint32 pan);
SDE_ERR sdDrvMidiSetPitch(SDMIDI handle, Sint32 pitch);
SDE_ERR sdDrvMidiSetSpeed(SDMIDI handle, Sint16 speed);
/* the same for a one-shot port's volume, pan and pitch */
SDE_ERR sdDrvShotSetVol(SDSHOT handle, Sint8 vol);
SDE_ERR sdDrvShotSetPan(SDSHOT handle, Sint8 pan);
SDE_ERR sdDrvShotSetPitch(SDSHOT handle, Sint16 pitch);
/* the same for channel ch of a stream port, or with SDD_PSTM_PORT_SLOT_ALL
 * for each channel the port plays. any other ch queues nothing.
 * sdDrvPstmSetVol and sdDrvPstmSetPan return the last command's result, and
 * sdDrvPstmSetPitch stops at a failure */
/* @bug each reports a failure to sdSysErrTrap as the sdPstmSet call's for
 * its level */
SDE_ERR sdDrvPstmSetVol(SDPSTM handle, Sint8 ch, Sint8 vol);
SDE_ERR sdDrvPstmSetPan(SDPSTM handle, Sint8 ch, Sint8 pan);
SDE_ERR sdDrvPstmSetPitch(SDPSTM handle, Sint8 ch, Sint16 pitch);

SDE_ERR sdPstmGetVol(SDPSTM handle, Sint8 ch, Sint8 *vol);
SDE_ERR sdPstmGetPan(SDPSTM handle, Sint8 ch, Sint8 *pan);
SDE_ERR sdPstmGetFxLev(SDPSTM handle, Sint8 ch, Sint8 *fx_lev);
SDE_ERR sdPstmGetDrctLev(SDPSTM handle, Sint8 ch, Sint8 *drct_lev);
SDE_ERR sdPstmGetPitch(SDPSTM handle, Sint8 ch, Sint16 *pitch);
SDE_ERR sdPstmGetTotalSmpFrame(SDPSTM handle, Sint8 ch, Uint32 *cur_smp_frame);
SDE_ERR sdPstmGetErr(SDPSTM handle, Sint8 ch, Uint32 *err);
/* store in *flg the SDD_PORT_FLG_ bits of channel ch's slot, as the
 * driver's status has them. the four SDD_PORT_FLG_CHG_ bits come from the
 * channel's steps instead, as in sdMidiGetFlg. it returns SDE_ERR_PTR_NULL
 * for a null flg, and SDE_ERR_PRM_OVER_RANGE for a ch the port doesn't
 * play */
SDE_ERR sdPstmGetFlg(SDPSTM handle, Sint8 ch, Uint32 *flg);

#endif
