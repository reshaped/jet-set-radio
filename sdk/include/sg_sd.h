/* the Dreamcast sound library's public calls and types */
#ifndef SG_SD_H
#define SG_SD_H
#include <sg_xpt.h>

/* a call's result. a failure is any result but SDE_ERR_NOTHING. three rules
 * hold for every call the library defines, unless its comment says
 * otherwise. a call returns SDE_ERR_NO_INIT while the library isn't
 * started. it returns SDE_ERR_HANDLE_NULL for a null handle. it reports a
 * failure as its own to sdSysErrTrap, which calls the error callback,
 * before it returns it */
/* @bug sdSysErrTrap reads the error callback from the library's work,
 * through a null pointer while the library isn't started */
typedef enum SDE_ERR {
    SDE_ERR_NOTHING = 0x00000000,
    SDE_ERR_PRM_OVER_RANGE = 0x03000001,
    /* a block for the DMA whose size isn't a multiple of 32 */
    SDE_ERR_PRM_ILLEGAL_VALUE = 0x03000002,
    /* too few free slots to open the port. a slot is one of the driver's 64
     * voices */
    SDE_ERR_MODULE_SLOT_NO_ENOUGH = 0x05000001,
    /* a block whose transfer is under way */
    SDE_ERR_MEMBLK_ALREADY_TRANSFER = 0x06000001,
    SDE_ERR_MEMBLK_QUEUE_NO_ENOUGH = 0x06000101, /* a full queue of blocks */
    /* every block is made, or every port of the kind is open */
    SDE_ERR_HANDLE_NO_ENOUGH = 0x07000101,
    SDE_ERR_HANDLE_ILLEGAL_VALUE = 0x07000102,
    SDE_ERR_HANDLE_NULL = 0x07000103,
    SDE_ERR_PTR_ILLEGAL_VALUE = 0x07000202, /* a pointer of all ones */
    SDE_ERR_PTR_NULL = 0x07000203,
    SDE_ERR_BANK_ILLEGAL_TYPE = 0x09000001, /* a kind that has no banks */
    /* a bank number its kind doesn't have */
    SDE_ERR_BANK_ILLEGAL_NUM = 0x09000004,
    /* data whose header names another kind than the call takes */
    SDE_ERR_DATA_ILLEGAL_TYPE = 0x09000101,
    /* multi-unit data whose version isn't 2 */
    SDE_ERR_DATA_ILLEGAL_VER = 0x09000102,
    /* a bank mapped at address 0, or with no size */
    SDE_ERR_BANK_NO_MAPPING = 0x09000110,
    /* a full queue of commands for the driver, or a full batch of them */
    SDE_ERR_HOST_CMD_BUF_NO_ENOUGH = 0x0a000001,
    /* one of the sound processor's vectors isn't a branch */
    SDE_ERR_DRV_PROBLEM = 0x0b000001,
    /* a sound driver whose version isn't 2 */
    SDE_ERR_DRV_ILLEGAL_VER = 0x0b000002,
    /* commands sent earlier are still in transfer, or the byte the library
     * set after them isn't 0 yet */
    SDE_ERR_DRV_BUSY = 0x0b000003,
    /* the library isn't started: sdLibInit hasn't run, or sdSysFinish has */
    SDE_ERR_NO_INIT = 0x0d000001,
    SDE_ERR_ALREADY_INIT = 0x0d000002,
    /* a sound memory address that isn't a multiple of 4 */
    SDE_ERR_SND_MEM_ADR_ERR = 0x0f010101,
    SDE_ERR_UNKNOW_NUM = 0x7fffffff
} SDE_ERR;

/* four characters as one long, d1 in its low byte */
#define SDD_CHAR32(d1, d2, d3, d4)                                             \
    ((d1) | ((d2) << 8) | ((d3) << 16) | ((d4) << 24))
/* the kinds of sound data, each a tag of four characters */
typedef enum SDE_DATA_TYPE {
    SDE_DATA_TYPE_DRV = SDD_CHAR32('S', 'D', 'R', 'V'),
    SDE_DATA_TYPE_MULTI_UNIT = SDD_CHAR32('S', 'M', 'L', 'T'),
    SDE_DATA_TYPE_MIDI_DRM_BANK = SDD_CHAR32('S', 'M', 'D', 'B'),
    SDE_DATA_TYPE_MIDI_SEQ_BANK = SDD_CHAR32('S', 'M', 'S', 'B'),
    SDE_DATA_TYPE_MIDI_PRG_BANK = SDD_CHAR32('S', 'M', 'P', 'B'),
    SDE_DATA_TYPE_SHOT_BANK = SDD_CHAR32('S', 'O', 'S', 'B'),
    SDE_DATA_TYPE_PSTM_RING_BUF = SDD_CHAR32('S', 'P', 'S', 'R'),
    SDE_DATA_TYPE_FX_OUT_BANK = SDD_CHAR32('S', 'F', 'O', 'B'),
    SDE_DATA_TYPE_FX_PRG_BANK = SDD_CHAR32('S', 'F', 'P', 'B'),
    SDE_DATA_TYPE_FX_PRG_WRK = SDD_CHAR32('S', 'F', 'P', 'W')
} SDE_DATA_TYPE;

#define SDD_BIT(x) (1 << (x))
/* a port's flags, as a GetFlg call stores them. the driver's status of the
 * port gives every bit but the four CHG bits. each of those is set while
 * the library fades that level, and clear otherwise */
#define SDD_PORT_FLG_PLAY ((Uint32)SDD_BIT(0))
#define SDD_PORT_FLG_PAUSE ((Uint32)SDD_BIT(1))
#define SDD_PORT_FLG_CHG_VOL ((Uint32)SDD_BIT(2))
#define SDD_PORT_FLG_CHG_SPEED ((Uint32)SDD_BIT(3))
#define SDD_PORT_FLG_CHG_PAN ((Uint32)SDD_BIT(4))
#define SDD_PORT_FLG_CHG_PITCH ((Uint32)SDD_BIT(5))
#define SDD_PORT_FLG_TROUBLE ((Uint32)SDD_BIT(7))
/* a bit of a port's errors, as sdMidiGetErr and sdShotGetErr store them */
#define SDD_PORT_ERR_PRIORITY_LOW ((Uint32)SDD_BIT(9))

/* a MIDI port's status. sdMidiGetStat fills each field with the sdMidiGet
 * call of its name, and rsv with 0 */
typedef struct SDS_MIDI_STAT {
    Sint16 rsv;
    Sint8 m_Vol;
    Sint8 m_Pan;
    Sint8 m_FxLev;
    Sint8 m_DrctLev;
    Sint16 m_Pitch;
    Sint16 m_Speed;
    Uint32 m_TotalBeatTime;
    Sint32 m_CurAdr;
    Uint32 m_Err; /* SDD_PORT_ERR_ bits */
    Uint32 m_Flg; /* SDD_PORT_FLG_ bits */
} SDS_MIDI_STAT;

/* a one-shot port's status, which sdShotGetStat fills likewise. rsv and
 * rsv2 get 0 */
typedef struct SDS_SHOT_STAT {
    Sint16 rsv;
    Sint8 m_Vol, m_Pan, m_FxLev, m_DrctLev;
    Sint16 m_Pitch, rsv2;
    Uint32 m_TotalSmpFrame;
    Sint32 m_CurAdr;
    Uint32 m_Err, m_Flg;
} SDS_SHOT_STAT;

typedef struct SDS_PSTM_STAT {
    Sint16 rsv;
    Sint8 m_Vol, m_Pan, m_FxLev, m_DrctLev;
    Sint16 m_Pitch, rsv2;
    Uint32 m_TotalSmpFrame;
    Sint32 m_CurAdr;
    Uint32 m_Err, m_Flg;
} SDS_PSTM_STAT;

/* a MIDI message's bytes */
typedef struct SDS_MIDI_MES {
    Uint8 m_Member[4];
} SDS_MIDI_MES;
/* a MIDI message's kinds: the high four bits of its first byte. MONO_PRES
 * and POLY_PRES hold each other's MIDI value. in MIDI 0xa0 is one key's
 * pressure, and 0xd0 the whole channel's */
#define SDD_MIDI_MES_NOTE_OFF 0x80
#define SDD_MIDI_MES_NOTE_ON 0x90
#define SDD_MIDI_MES_MONO_PRES 0xa0
#define SDD_MIDI_MES_CTL_CHG 0xb0
#define SDD_MIDI_MES_PRG_CHG 0xc0
#define SDD_MIDI_MES_POLY_PRES 0xd0
#define SDD_MIDI_MES_PITCH_BEND 0xe0

/* the error callback, which sdSysErrTrap calls. result is the failure, and
 * func the address of the call that reports it. a few calls report a
 * failure as another call's, which their comments name. msg is null */
typedef void (*SD_ERR_CALLBACK_FUNC)(void *func, SDE_ERR result, char *msg);

/* how many blocks the library has, and how many can wait for a transfer */
#define SDD_MEMBLK_HANDLE_NUM 64
#define SDD_MEMBLK_QUEUE_NUM 64
/* the most slots sdSysSetSlotMax gives each kind of port: MIDI, one-shot
 * and stream. the driver has 64 slots in all */
#define SDD_MIDI_SLOT_NUM 64
#define SDD_SHOT_SLOT_NUM 64
#define SDD_PSTM_SLOT_NUM 16
/* the most channels a stream port has. each channel plays in one slot */
#define SDD_PSTM_PORT_SLOT_NUM 4
/* the channel number that stands for every channel of a stream port */
#define SDD_PSTM_PORT_SLOT_ALL ((Sint8)0xff)
/* the filter level that leaves a stream port's channel unfiltered */
#define SDD_PSTM_PORT_SLOT_FILTER_THROUGH ((Sint16) - 1)
/* the format of a stream's samples */
typedef enum SDE_PCM_TYPE {
    SDE_PCM_TYPE_8BIT_LINEAR,
    SDE_PCM_TYPE_16BIT_LINEAR,
    SDE_PCM_TYPE_4BIT_ADPCM,
    SDE_PCM_TYPE_8BIT_PCM = SDE_PCM_TYPE_8BIT_LINEAR,
    SDE_PCM_TYPE_16BIT_PCM = SDE_PCM_TYPE_16BIT_LINEAR
} SDE_PCM_TYPE;
/* how many MIDI ports the library has */
#define SDD_MIDI_PORT_NUM 8

/* what a port's handle is declared to point to. the library reads a handle
 * as the address of the port's record instead */
typedef struct SDS_PORT_REF {
    void *m_Ref;
} SDS_PORT_REF;
typedef SDS_PORT_REF *SDHANDLE;
/* the handle of a port of each kind: MIDI, one-shot and stream */
typedef SDHANDLE *SDMIDI;
typedef SDHANDLE *SDSHOT;
typedef SDHANDLE *SDPSTM;

/* the handle of a block: a run of main memory to carry to sound memory */
typedef struct SDS_MEMBLK *SDMEMBLK;
/* what a block calls after its transfer, with the argument sdMemBlkSetPrm
 * took for it */
typedef void (*SD_MEMBLK_CALLBACK_FUNC)(void *first_arg);
/* given as a block's callback, it makes sdMemBlkTransfer return only once
 * the transfer has ended. nothing is called for such a block */
#define SDD_MEMBLK_SYNC_FUNC ((SD_MEMBLK_CALLBACK_FUNC)0xffffffff)
/* where a block's transfer stands: not started, ended, or under way */
typedef enum SDE_MEMBLK_STAT {
    SDE_MEMBLK_STAT_TRANSFER_REMAIN,
    SDE_MEMBLK_STAT_TRANSFER_FINISHED,
    SDE_MEMBLK_STAT_TRANSFER_PROGRESS
} SDE_MEMBLK_STAT;

/* how blocks travel: copied by the CPU, or by the G2 bus's DMA */
typedef enum SDE_MEMBLK_TRANSFER_MODE {
    SDE_MEMBLK_TRANSFER_MODE_CPU,
    SDE_MEMBLK_TRANSFER_MODE_DMA
} SDE_MEMBLK_TRANSFER_MODE;

/* test that handle addresses a block's record, made or free. it returns
 * SDE_ERR_HANDLE_NULL for a handle of all ones, as for null. it returns
 * SDE_ERR_HANDLE_ILLEGAL_VALUE for a record with neither tag.
 * sdMemBlkDestroy, sdMemBlkSetPrm, sdMemBlkGetStat and sdMemBlkTransfer
 * each return its failure first */
SDE_ERR sdMemBlkCheck(SDMEMBLK handle);
/* make a block: take the first free record, and store its handle in
 * *handle. the block starts with no bytes and no callback. where all
 * SDD_MEMBLK_HANDLE_NUM are made it stores null and returns
 * SDE_ERR_HANDLE_NO_ENOUGH. every interrupt is masked while it runs. it
 * doesn't test handle for null */
/* @bug sdMemBlkCreate reads the library's work before it tests that the
 * library is started. while the library isn't started, that read is through
 * a null pointer */
SDE_ERR sdMemBlkCreate(SDMEMBLK *handle);
/* free the block's record. it returns SDE_ERR_HANDLE_ILLEGAL_VALUE for a
 * record that is already free */
/* @bug the call never returns for a block whose stat is
 * SDE_MEMBLK_STAT_TRANSFER_PROGRESS. that is a block whose transfer waits or
 * is under way, or one a failed sdMemBlkTransfer left so. there the call
 * reads the block's stat forever, with every interrupt masked */
SDE_ERR sdMemBlkDestroy(SDMEMBLK handle);
/* give the block the src_blk_sz bytes at src_blk_ptr to carry.
 * callback_func is what its transfer calls at its end, with
 * callback_first_arg. it returns SDE_ERR_MEMBLK_ALREADY_TRANSFER, and sets
 * nothing, for a block whose transfer is under way. every interrupt is
 * masked while it runs */
SDE_ERR sdMemBlkSetPrm(SDMEMBLK handle, const void *src_blk_ptr,
                       const Sint32 src_blk_sz,
                       const SD_MEMBLK_CALLBACK_FUNC callback_func,
                       const void *callback_first_arg);
/* store where the block's transfer stands in *stat. it returns
 * SDE_ERR_PTR_NULL for a null stat. every interrupt is masked while it
 * runs */
SDE_ERR sdMemBlkGetStat(SDMEMBLK handle, SDE_MEMBLK_STAT *stat);
/* carry the block's bytes to dst_adr of sound memory. in CPU mode the copy
 * is done when sdMemBlkTransfer returns. in DMA mode the block joins the
 * queue. its DMA starts at once if none is under way, and otherwise when
 * those ahead of it end. a block whose callback is SDD_MEMBLK_SYNC_FUNC keeps
 * the call until its transfer has ended. every interrupt is masked while the
 * call runs.
 *
 * it returns SDE_ERR_MEMBLK_ALREADY_TRANSFER for a block whose stat is
 * SDE_MEMBLK_STAT_TRANSFER_PROGRESS. the call sets that stat before it
 * copies or queues the block.
 *
 * a DMA's size must be a multiple of 32. for another size no DMA starts.
 * it returns SDE_ERR_PRM_ILLEGAL_VALUE only where that DMA would have
 * started at once */
/* @bug a failure after the call sets SDE_MEMBLK_STAT_TRANSFER_PROGRESS
 * leaves the block's stat there. a DMA that never starts for its size leaves
 * it there too. sdMemBlkSetPrm and sdMemBlkTransfer then refuse the block, and
 * sdMemBlkDestroy never returns for it */
SDE_ERR sdMemBlkTransfer(SDMEMBLK handle, Sint32 dst_adr);
/* set how blocks travel from now on. it first runs sdSysServer until no
 * block is in transfer. every interrupt is masked while it runs. before the
 * library is started it sets nothing. it returns SDE_ERR_NOTHING */
SDE_ERR sdMemBlkSetTransferMode(SDE_MEMBLK_TRANSFER_MODE transfer_mode);

/* carry the block to where bank bank_num of bank_type is mapped. it doesn't
 * test that the block fits the bank. it returns sdSndMemGetBankStat's
 * failure for the bank. it returns SDE_ERR_BANK_NO_MAPPING for a bank
 * mapped at address 0, or with a size of 0 or less. otherwise it returns
 * sdMemBlkTransfer's result */
SDE_ERR sdBankDownload(SDMEMBLK handle, const SDE_DATA_TYPE bank_type,
                       const Sint8 bank_num);
/* map and fill banks from multi-unit data, which the block holds as
 * sdMemBlkSetPrm gave it. the data opens with a header, then a table with a
 * row for each bank. a row names a bank by its kind and number. it gives
 * where to map the bank and its size, and data to carry there. a row maps
 * its bank as sdSndMemAllocateBank does, unless the bank's size is below 0.
 * it then carries its data to the bank, unless the data's size is 0 or
 * less. the call waits for each transfer. it stops at the first failure and
 * returns it, with the earlier rows done.
 *
 * it returns SDE_ERR_PTR_NULL for a block whose bytes are null or all ones.
 * it returns SDE_ERR_DATA_ILLEGAL_TYPE for data that isn't multi-unit data,
 * and SDE_ERR_DATA_ILLEGAL_VER for a version other than 2. it doesn't test
 * that the table and the data lie inside the block. neither it nor
 * sdBankDownload tests that a row's data fits its bank */
SDE_ERR sdMultiUnitDownload(SDMEMBLK handle);
/* start the sound driver from its data, which the block holds as
 * sdMemBlkSetPrm gave it. the data opens with a header that gives its size.
 * with the sound processor held in reset, the call clears sound memory. it
 * copies the data that follows the header to address 0. it then releases
 * the processor and waits until the driver runs. last it calls the block's
 * callback. no wait has a limit, and no step's result is tested.
 *
 * it returns SDE_ERR_DATA_ILLEGAL_TYPE for data that isn't a driver's, and
 * SDE_ERR_DRV_ILLEGAL_VER for a driver whose version isn't 2. it doesn't
 * test that the library is started */
SDE_ERR sdDrvInit(SDMEMBLK handle);
/* test that the sound processor's eight vectors, the first longs of sound
 * memory, each hold an ARM branch. it returns SDE_ERR_DRV_PROBLEM for one
 * that doesn't. it returns SDE_ERR_NO_INIT while no driver runs, too */
SDE_ERR sdDrvCheckExecute(void);
/* store in *count_num the count the driver raises while it runs. while no
 * driver runs, or the library isn't started, it stores all ones and returns
 * SDE_ERR_NO_INIT. it returns SDE_ERR_PTR_NULL for a null count_num */
SDE_ERR sdDrvGetExecuteCounter(Uint32 *count_num);
/* start the library, and have sdSysVsyncServer run at each vertical blank.
 * every interrupt is masked while it runs. it reads none of its
 * parameters: the library uses its own memory and sizes. it returns
 * SDE_ERR_ALREADY_INIT for a library that is started */
SDE_ERR sdLibInit(void *wrk_ptr, Sint32 mem_blk_handle_max,
                  Sint32 second_host_cmd_max);
/* stop the library. it finishes the sound driver if one runs, as
 * sdDrvFinish does. it then holds the sound processor in reset and clears
 * sound memory. last it takes sdSysVsyncServer off the vertical blank, and
 * closes the blocks' DMA channel. every interrupt is masked while it runs */
SDE_ERR sdSysFinish(void);
/* set the error callback that sdSysErrTrap calls, or none with null */
SDE_ERR sdSysSetErrCallback(const SD_ERR_CALLBACK_FUNC callback);
/* send queued commands on to the driver, then call sdMemBlkServer, which
 * sd_work.h describes. it does both only if the library is started and the
 * driver runs. every interrupt is masked while it runs. it returns
 * SDE_ERR_NOTHING in every case */
SDE_ERR sdSysServer(void);
/* send queued commands on to the driver, if the library is started and the
 * driver runs. it returns SDE_ERR_NOTHING in every case: a failure to send
 * isn't passed back */
SDE_ERR sdSysFlushHostCmd(void);
typedef enum SDE_HOST_CMD_FLUSH_MODE {
    SDE_HOST_CMD_FLUSH_MODE_NORMAL,
    SDE_HOST_CMD_FLUSH_MODE_FORCE,
    SDE_HOST_CMD_FLUSH_MODE_FORCE_ALL
} SDE_HOST_CMD_FLUSH_MODE;
SDE_ERR sdSysHostCmdBufFlush(const SDE_HOST_CMD_FLUSH_MODE mode);
/* give each kind of port its slots. it queues the command, and records the
 * three counts once that is queued. it returns SDE_ERR_PRM_OVER_RANGE for a
 * count below 0 or above its kind's SDD_ maximum. it returns the same for
 * counts that sum to more than the driver's 64 slots. it doesn't test the
 * counts against the slots that open ports have taken */
SDE_ERR sdSysSetSlotMax(Sint32 midi_slot_max, Sint32 shot_slot_max,
                        Sint32 pstm_slot_max);

/* whether the driver pans sounds */
typedef enum SDE_PAN_MODE {
    SDE_PAN_MODE_MONO,
    SDE_PAN_MODE_STEREO,
    SDE_PAN_MODE_DISABLE = SDE_PAN_MODE_MONO,
    SDE_PAN_MODE_ENABLE = SDE_PAN_MODE_STEREO
} SDE_PAN_MODE;

/* queue the command that sets the volume of all sound. it carries vol's
 * low four bits, so vol counts from 0 to 15 */
SDE_ERR sdSndSetMasterVol(const Sint8 vol);
/* queue the command that sets the pan mode. it returns
 * SDE_ERR_PRM_OVER_RANGE for a pan_mode that is neither SDE_PAN_MODE_MONO
 * nor SDE_PAN_MODE_STEREO */
SDE_ERR sdSndSetPanMode(const SDE_PAN_MODE pan_mode);
/* queue two commands: one chooses the effect program by its number, the
 * other the effect output. it returns SDE_ERR_PRM_OVER_RANGE, and queues
 * neither, for a negative number */
SDE_ERR sdSndSetFxPrg(const Sint8 new_fx_prg_num, const Sint8 new_fx_out_num);
/* queue the command that clears the effect program */
SDE_ERR sdSndClearFxPrg(void);
/* queue the command that stops every sound. once it is queued, each stream
 * port's transfers start over, as after sdPstmStop */
SDE_ERR sdSndStopAll(void);

/* a stream port plays up to SDD_PSTM_PORT_SLOT_NUM channels. each channel
 * has a slot, and a ring buffer in sound memory that
 * sdPstmTransferWaveData fills. a channel uses no more of its ring buffer
 * than its format's SD_PSTM_RING_MAX_, in sd_work.h. target_slot is a
 * channel's number, from 0. to sdPstmResetPrm and the sdPstmSet calls,
 * SDD_PSTM_PORT_SLOT_ALL names every channel. unless its comment says
 * otherwise, a call returns SDE_ERR_PRM_OVER_RANGE for a target_slot the
 * port doesn't play */

/* open a stream port of use_slot_num channels, 1 to SDD_PSTM_PORT_SLOT_NUM,
 * and store its handle in *handle. an int follows for each channel: the
 * number of its ring buffer's bank, from 0 to 15. each channel takes the
 * first stream slot that no port has. its base levels start at 0, with the
 * pan in the middle and no filter. every interrupt is masked while the call
 * runs. it returns SDE_ERR_PRM_OVER_RANGE for a use_slot_num or a bank
 * outside its range. it returns SDE_ERR_MODULE_SLOT_NO_ENOUGH where fewer
 * than use_slot_num stream slots are free, and SDE_ERR_HANDLE_NO_ENOUGH
 * where every stream port is open. it doesn't test handle for null */
SDE_ERR sdPstmOpenPort(SDPSTM *handle, const Sint8 use_slot_num, ...);
/* close a stream port: stop it as sdPstmStop does, reset its levels, and
 * free its slots. where the stop fails, it returns that failure, and the port
 * stays open */
/* @bug a failure to reset the levels goes unseen */
SDE_ERR sdPstmClosePort(SDPSTM handle);
/* set how many channels the port plays, then reset every channel's levels
 * as sdPstmResetPrm does. it returns SDE_ERR_PRM_OVER_RANGE for a
 * use_slot_num below 1 or above the count the port was opened with */
SDE_ERR sdPstmSetUseSlotNum(SDPSTM handle, const Sint8 use_slot_num);
/* set a channel's base levels: its volume, pan, effect channel and level,
 * direct level and filter. the channel starts with them at the next
 * sdPstmPlay, whose command carries them. this call queues no command */
SDE_ERR sdPstmSetBasePrm(SDPSTM handle, const Sint8 target_slot,
                         const Sint8 base_vol, const Sint8 base_pan,
                         const Sint8 fx_in_ch, const Sint8 base_fx_lev,
                         const Sint8 base_drct_lev,
                         const Sint16 base_filter_lev,
                         const Sint8 base_filter_q);
/* queue the command that starts each channel the port plays. a channel
 * plays its ring buffer as pcm_type samples at freq hertz, from its base
 * levels. the call stops at the first command that isn't queued. it returns
 * SDE_ERR_PRM_OVER_RANGE for a pcm_type that isn't one of the three */
/* @bug the port keeps a refused pcm_type as its format */
SDE_ERR sdPstmPlay(SDPSTM handle, const SDE_PCM_TYPE pcm_type,
                   const Uint16 freq);
/* queue the command that stops each channel the port plays. the port's
 * transfers then start over, with each ring buffer taken as empty. a
 * command that isn't queued ends the call before that */
SDE_ERR sdPstmStop(SDPSTM handle);
/* queue the command that resets channel target_slot's levels in the driver,
 * and zero the library's record of them. here target_slot counts over the
 * SDD_PSTM_PORT_SLOT_NUM channels a port can have. a channel with no slot
 * is passed over. for any other target_slot it resets nothing and returns
 * SDE_ERR_NOTHING */
SDE_ERR sdPstmResetPrm(SDPSTM handle, const Sint8 target_slot);
SDE_ERR sdPstmGetStat(SDPSTM handle, const Sint8 ch, SDS_PSTM_STAT *stat);
/* store in *cur_smp_adr how far into its ring buffer channel target_slot
 * plays, in bytes. the driver counts in samples: the call doubles a 16-bit
 * count and halves an ADPCM one. it returns SDE_ERR_PTR_NULL for a null
 * cur_smp_adr */
SDE_ERR sdPstmGetCurAdr(SDPSTM handle, const Sint8 target_slot,
                        Sint32 *cur_smp_adr);
/* store in *flg whether channel target_slot's ring buffer has room for
 * data_sz more bytes. a channel not played since its port was opened or
 * stopped has the whole buffer as room. transfers before the play don't
 * lessen it. for such a channel a data_sz larger than the buffer returns
 * SDE_ERR_PRM_OVER_RANGE. once the channel plays, the room runs from where
 * the last transfer ended to where the channel plays. where the channel
 * plays behind where that transfer ended, the room runs to the buffer's end
 * instead. it returns SDE_ERR_PTR_NULL for a null flg, and doesn't test
 * target_slot */
SDE_ERR sdPstmIsTransferWaveData(SDPSTM handle, const Sint8 target_slot,
                                 const Sint32 data_sz, Bool *flg);
/* carry block memblk to channel target_slot's ring buffer, to where the
 * last transfer ended. it returns SDE_ERR_PRM_OVER_RANGE for a block that
 * would pass the buffer's end. a block that ends at the buffer's end sends
 * the next to its start.
 *
 * in DMA mode it returns before the transfer ends, even where
 * memblk's callback is SDD_MEMBLK_SYNC_FUNC. at the transfer's end the
 * library calls memblk's callback as sdMemBlkSetPrm gave it. it finds
 * memblk then through one record for each channel, which each call
 * replaces. so a channel's transfer must end before the call for its next.
 * otherwise the first transfer's end calls the second block's callback, and
 * the first block's is never called.
 *
 * after a transfer to the buffer's start, the next call copies the buffer's
 * first long. the copy lands just past the buffer's end. the bank must hold
 * those four bytes past the ones the stream uses.
 *
 * it returns SDE_ERR_HANDLE_NULL for a null memblk, too */
/* @bug the place for the next block advances even where the transfer
 * fails, and that failure isn't returned. the call doesn't test target_slot
 * below 0 */
SDE_ERR sdPstmTransferWaveData(SDPSTM handle, const Sint8 target_slot,
                               SDMEMBLK memblk);
/* set a channel's volume, pan or pitch, at once or over a fade, as
 * sdMidiSetVol does a port's. each returns SDE_ERR_PRM_OVER_RANGE for a
 * negative fade_time. sdPstmSetVol and sdPstmSetPan have by then changed
 * the level a channel fades toward. sdPstmSetPitch has changed nothing */
SDE_ERR sdPstmSetVol(SDPSTM handle, const Sint8 target_slot, const Sint8 vol,
                     const Sint32 fade_time);
SDE_ERR sdPstmSetPan(SDPSTM handle, const Sint8 target_slot, const Sint8 pan,
                     const Sint32 fade_time);
SDE_ERR sdPstmSetPitch(SDPSTM handle, const Sint8 target_slot,
                       const Sint16 pitch, const Sint32 fade_time);
/* queue the command that sets a channel's direct level in the driver. for
 * several channels it returns the last command's result */
SDE_ERR sdPstmSetDrctLev(SDPSTM handle, const Sint8 target_slot,
                         const Sint8 drct_lev);
/* queue the command that feeds a channel to effect channel fx_in_ch at
 * level fx_base_lev. a fx_in_ch of -1 feeds it to none. the command marks
 * that with its highest level, so a fx_base_lev of 127 is sent as 126. for
 * several channels it returns the last command's result */
SDE_ERR sdPstmSetFxCh(SDPSTM handle, const Sint8 target_slot,
                      const Sint8 fx_in_ch, const Sint8 fx_base_lev);

/* store where bank bank_num of data_type is mapped in sound memory, and its
 * size. the answer is the library's own record of the mapping. it returns
 * SDE_ERR_PTR_NULL for a null allocate_ptr, but SDE_ERR_PRM_OVER_RANGE for
 * a null allocate_size. for a data_type that has no banks it stores 0 and
 * -1 with its failure. for a bank_num the kind doesn't have it stores
 * nothing, and returns SDE_ERR_BANK_ILLEGAL_NUM */
SDE_ERR sdSndMemGetBankStat(const SDE_DATA_TYPE data_type, const Sint8 bank_num,
                            Sint32 *allocate_ptr, Sint32 *allocate_size);

/* open a MIDI port, and store its handle in *handle. with a null handle it
 * opens nothing and returns SDE_ERR_NOTHING. where all SDD_MIDI_PORT_NUM
 * are open it stores null and returns SDE_ERR_HANDLE_NO_ENOUGH */
SDE_ERR sdMidiOpenPort(SDMIDI *handle);
/* close a MIDI port: stop its sequence, reset its levels, and mark it not
 * open. a step that fails ends the call, with the port still open */
SDE_ERR sdMidiClosePort(SDMIDI handle);
/* queue the command that resets the port's levels in the driver. once it
 * is queued, zero the library's record of them */
SDE_ERR sdMidiResetPrm(SDMIDI handle);
/* fill *midi_stat. it returns SDE_ERR_PTR_NULL for a null midi_stat. it
 * ignores the result of the call it makes for each field */
SDE_ERR sdMidiGetStat(SDMIDI handle, SDS_MIDI_STAT *midi_stat);
/* store in *cur_adr the port's current address, as the driver's status
 * gives it. it returns SDE_ERR_PTR_NULL for a null cur_adr */
SDE_ERR sdMidiGetCurAdr(SDMIDI handle, Sint32 *cur_adr);
/* store in *cur_beat_time the port's total beat time, as the driver's
 * status gives it. it doesn't test cur_beat_time for null */
SDE_ERR sdMidiGetTotalBeatTime(SDMIDI handle, Uint32 *cur_beat_time);
SDE_ERR sdMidiResetAllPrm(void);

SDE_ERR sdMidiSetMes(SDMIDI handle, SDS_MIDI_MES *midi_mes_ptr,
                     const Uint8 midi_mes, ...);

/* queue the command that plays sequence data_num of sequence bank bank_num
 * on the port. priority runs from 0 to 31. it returns
 * SDE_ERR_PRM_OVER_RANGE for another priority, or for a negative bank_num
 * or data_num. it returns SDE_ERR_BANK_NO_MAPPING for a bank mapped at
 * address 0 or with a size of 0. bank_num must be below 16 */
/* @bug for a bank_num of 16 or more, the call tests a mapping it hasn't
 * read */
SDE_ERR sdMidiPlay(SDMIDI handle, const Sint8 bank_num, const Sint8 data_num,
                   const Sint8 priority);
/* queue the command that stops the port's sequence */
SDE_ERR sdMidiStop(SDMIDI handle);
SDE_ERR sdMidiPause(SDMIDI handle);
/* queue the command that continues the port's sequence. no call of the
 * library pauses one */
SDE_ERR sdMidiContinue(SDMIDI handle);
SDE_ERR sdMidiSendMes(SDMIDI handle, const SDS_MIDI_MES *midi_mes_ptr,
                      const Sint8 priority);
/* set the port's volume, pan or pitch. with a fade_time of 0 the level
 * changes at once. a positive fade_time fades it, and counts 16 to a
 * vertical blank. a fade takes fade_time / 16 steps: one now, then one at
 * each vertical blank. each step is the distance to the new level divided
 * by that count, both in integers. a step of 0 changes the level at once.
 * each call queues the command for the level it has reached. each returns
 * SDE_ERR_PRM_OVER_RANGE for a negative fade_time, having changed the level
 * a fade heads for */
/* @bug a fade_time from 1 to 15 makes the count of steps 0, and the call
 * divides by it. in the GCC port such a fade_time changes the level at
 * once */
SDE_ERR sdMidiSetVol(SDMIDI handle, const Sint8 vol, const Sint32 fade_time);
SDE_ERR sdMidiSetPan(SDMIDI handle, const Sint8 pan, const Sint32 fade_time);
SDE_ERR sdMidiSetPitch(SDMIDI handle, const Sint16 pitch,
                       const Sint32 fade_time);
/* queue the command that sets the port's effect level, with no fade */
SDE_ERR sdMidiSetFxLev(SDMIDI handle, const Sint8 fx_lev);

/* open a one-shot port, and store its handle in *handle. the port counts
 * as one slot taken until it is closed. it returns
 * SDE_ERR_MODULE_SLOT_NO_ENOUGH while the slots taken equal those
 * sdSysSetSlotMax gave. where all the one-shot ports are open it stores null
 * and returns SDE_ERR_HANDLE_NO_ENOUGH */
/* @bug the call doesn't refuse while the slots taken exceed those
 * sdSysSetSlotMax gave */
SDE_ERR sdShotOpenPort(SDSHOT *handle);
/* close a one-shot port: stop it, reset its levels, and mark it not open.
 * unlike sdMidiClosePort it goes on past a failure to stop or reset */
SDE_ERR sdShotClosePort(SDSHOT handle);
/* fill *shot_stat, as sdMidiGetStat fills a MIDI port's */
SDE_ERR sdShotGetStat(SDSHOT handle, SDS_SHOT_STAT *shot_stat);
/* store 0 in *cur_smp_adr, or nothing where that is null. it returns
 * SDE_ERR_NOTHING either way */
SDE_ERR sdShotGetCurAdr(SDSHOT handle, Sint32 *cur_smp_adr);
/* store in *cur_smp_frame the port's total sample frames, as the driver's
 * status gives them. it doesn't test cur_smp_frame for null */
SDE_ERR sdShotGetTotalSmpFrame(SDSHOT handle, Uint32 *cur_smp_frame);
/* the calls from here to sdShotStop are a one-shot port's. each does what
 * the sdMidi call of its name does for a MIDI port. sdShotPlay plays a
 * sound of a one-shot bank. sdShotSetFxLev doesn't record the level in the
 * port's target and cur, as sdMidiSetFxLev does */
SDE_ERR sdShotPlay(SDSHOT handle, Sint8 bank_num, Sint8 data_num,
                   Sint8 priority);
SDE_ERR sdShotResetPrm(SDSHOT handle);
SDE_ERR sdShotSetPan(SDSHOT handle, const Sint8 pan, const Sint32 fade_time);
SDE_ERR sdShotSetPitch(SDSHOT handle, const Sint16 pitch,
                       const Sint32 fade_time);
SDE_ERR sdShotSetVol(SDSHOT handle, const Sint8 vol, const Sint32 fade_time);
SDE_ERR sdShotSetFxLev(SDSHOT handle, const Sint8 fx_lev);
SDE_ERR sdShotStop(SDSHOT handle);

SDE_ERR sdPstmSetUseCh(SDPSTM handle, const Sint8 use_ch);
/* read and write a byte of sound memory, as sd_work.h describes */
SDE_ERR sdSndMemReadUint8(Sint32 address, Uint8 *value);
SDE_ERR sdSndMemReadSint8(Sint32 address, Sint8 *value);
SDE_ERR sdSndMemWriteUint8(Sint32 address, Uint8 value);

#endif
