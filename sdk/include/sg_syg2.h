/* the G2 bus library: reads and writes of the bus, and the bus's four DMA
 * channels */
#ifndef SG_SYG2_H
#define SG_SYG2_H
#include <sg_xpt.h>

/* a call's result. SYE_G2_ERR_NOTHING means no error, and a call returns it
 * unless its comment names another */
typedef enum SYE_G2_ERR {
    SYE_G2_ERR_NOTHING = 0x00000000,
    SYE_G2_ERR_DMA_ALREADY_OPEN = 0x00090101,
    SYE_G2_ERR_DMA_NOT_OPEN = 0x00090102,
    SYE_G2_ERR_DMA_BUSY = 0x00090180,
    SYE_G2_ERR_UNKNOW = 0x7fffffff
} SYE_G2_ERR;

/* the size in bytes of each item a call moves */
typedef enum SYE_G2_DATA_WIDTH {
    SYE_G2_DATA_WIDTH_8BIT = 1,
    SYE_G2_DATA_WIDTH_16BIT = 2,
    SYE_G2_DATA_WIDTH_32BIT = 4
} SYE_G2_DATA_WIDTH;

/* how a call moves an address from one item to the next: not at all, up or
 * down */
typedef enum SYE_G2_ADR_MODE {
    SYE_G2_ADR_MODE_FIX,
    SYE_G2_ADR_MODE_ADD,
    SYE_G2_ADR_MODE_SUB
} SYE_G2_ADR_MODE;

/* a DMA channel's handle, as syG2DmaOpen stores it */
typedef struct SYS_G2_DMA_HANDLE *SYG2DMA;
/* the bus's DMA channels, by what each serves */
typedef enum SYE_G2_DMA_TYPE {
    SYE_G2_DMA_TYPE_AICA,
    SYE_G2_DMA_TYPE_EXT0,
    SYE_G2_DMA_TYPE_EXT1,
    SYE_G2_DMA_TYPE_DEV
} SYE_G2_DMA_TYPE;
/* which way a DMA transfer goes: from main memory to the bus, or back */
typedef enum SYE_G2_DMA_DIR {
    SYE_G2_DMA_DIR_ROOT_TO_G2,
    SYE_G2_DMA_DIR_G2_TO_ROOT
} SYE_G2_DMA_DIR;
/* syG2DmaTrigger's modes. it ORs the mode into the channel's mode
 * register */
typedef enum SYE_G2_DMA_TRIGGER {
    SYE_G2_DMA_TRIGGER_CPU = 0,
    SYE_G2_DMA_TRIGGER_INT = 2
} SYE_G2_DMA_TRIGGER;
/* what a DMA transfer calls when it ends, with the argument syG2DmaSetPrm
 * took for it */
typedef void (*SYE_G2_CALLBACK_FUNC)(void *arg);

/* start the library. every call below but syG2AicaFifoIsEmpty and
 * syG2FifoIsEmpty needs it first, for the work it lays out.
 *
 * it closes and disables every DMA channel. it gives the DMA protection
 * register main memory's first megabyte and its last. it adds
 * syG2DmaEndIntrruptHandler to the chain of each channel's end interrupt. a
 * second call adds the handler again. prm_ptr goes unread. every interrupt
 * is masked while it runs */
SYE_G2_ERR syG2SysInit(void *prm_ptr);

/* syG2Read copies data_num items of data_width from the bus at g2_adr to
 * buf_ptr. syG2Write copies them from buf_ptr to the bus at g2_adr. after
 * each item, src_mode moves the address read and dst_mode the address
 * written. a data_width that isn't a SYE_G2_DATA_WIDTH value copies
 * nothing. each mode must be a SYE_G2_ADR_MODE value. for any other, the
 * port holds the address fixed.
 *
 * each call masks every interrupt and suspends every DMA channel. it waits
 * until the bus's FIFO is empty, and then copies. syG2Write waits again
 * before each run of eight items, for the bus's FIFO and the sound chip's.
 * no wait has a time limit. at its end, each call resumes every channel,
 * whether or not the channel was suspended before */
/* @bug for a mode that is no SYE_G2_ADR_MODE value, the original moves the
 * address by an unset step */
SYE_G2_ERR syG2Read(void *g2_adr, void *buf_ptr, SYE_G2_DATA_WIDTH data_width,
                    Sint32 data_num, SYE_G2_ADR_MODE src_mode,
                    SYE_G2_ADR_MODE dst_mode);
SYE_G2_ERR syG2Write(void *buf_ptr, void *g2_adr, SYE_G2_DATA_WIDTH data_width,
                     Sint32 data_num, SYE_G2_ADR_MODE src_mode,
                     SYE_G2_ADR_MODE dst_mode);

/* syG2AicaFifoIsEmpty stores in *flg whether the sound chip's FIFO is
 * empty, and syG2FifoIsEmpty whether the bus's is */
SYE_G2_ERR syG2AicaFifoIsEmpty(Bool *flg);
SYE_G2_ERR syG2FifoIsEmpty(Bool *flg);
/* syG2AicaFifoWaitEmpty returns once the sound chip's FIFO is empty, and
 * syG2FifoWaitEmpty once the bus's is. neither wait has a time limit */
SYE_G2_ERR syG2AicaFifoWaitEmpty(void);
SYE_G2_ERR syG2FifoWaitEmpty(void);

/* each call from syG2DmaOpen to syG2DmaIsBusy masks every interrupt while it
 * works on a channel's record or registers. syG2DmaResume and
 * syG2DmaResumeAll don't. of the calls that take a handle, only
 * syG2DmaClose tests whether the channel is open */

/* open the DMA channel of type, and store its handle in *handle. the
 * channel opens with no transfer set and no callback. for a channel that is
 * open already, it returns SYE_G2_ERR_DMA_ALREADY_OPEN and leaves *handle
 * as it was. type must be a SYE_G2_DMA_TYPE value, unchecked */
SYE_G2_ERR syG2DmaOpen(SYG2DMA *handle, SYE_G2_DMA_TYPE type);
/* set the channel's next transfer, which its registers take at
 * syG2DmaTrigger. it moves sz bytes between g2_adr on the bus and
 * root_bus_adr in main memory, the way dir says. each address is taken as a
 * physical one and cut down to a multiple of 32. sz is cut down to a
 * multiple of 32 too, and loses its bits from 25 up. the transfer's end
 * calls callback with callback_1st_arg, unless callback is null.
 *
 * transfer_ctl and suspend_mode each stand for a bit of the channel's mode,
 * and TRUE turns its bit on */
/* @bug any other transfer_ctl leaves its bit as it was. any other
 * suspend_mode turns off transfer_ctl's bit, not its own. so suspend_mode's
 * bit, once on, stays on until the channel is opened again */
SYE_G2_ERR syG2DmaSetPrm(SYG2DMA handle, void *g2_adr, void *root_bus_adr,
                         Sint32 sz, SYE_G2_DMA_DIR dir, Bool transfer_ctl,
                         Bool suspend_mode, SYE_G2_CALLBACK_FUNC callback,
                         void *callback_1st_arg);
/* close the channel. it returns SYE_G2_ERR_DMA_NOT_OPEN for a channel that
 * isn't open. it leaves the channel's registers, and a transfer under way,
 * as they are */
SYE_G2_ERR syG2DmaClose(SYG2DMA handle);
/* start the transfer syG2DmaSetPrm set. it writes the transfer's main
 * memory back from the operand cache. then it loads the channel's
 * registers, enables the channel and sets its start register. any
 * triger_mode but SYE_G2_DMA_TRIGGER_CPU counts as SYE_G2_DMA_TRIGGER_INT.
 * while the channel's last transfer is under way, it returns
 * SYE_G2_ERR_DMA_BUSY and changes nothing */
SYE_G2_ERR syG2DmaTrigger(SYG2DMA handle, SYE_G2_DMA_TRIGGER triger_mode);
/* syG2DmaSuspend sets the channel's suspend register, and syG2DmaResume
 * clears it. syG2DmaSuspendAll and syG2DmaResumeAll do so for every
 * channel, open or not */
SYE_G2_ERR syG2DmaSuspend(SYG2DMA handle);
SYE_G2_ERR syG2DmaSuspendAll(void);
SYE_G2_ERR syG2DmaResume(SYG2DMA handle);
SYE_G2_ERR syG2DmaResumeAll(void);
/* store in *flg whether the channel's transfer is under way, as its start
 * register says */
SYE_G2_ERR syG2DmaIsBusy(SYG2DMA handle, Bool *flg);
/* what syG2SysInit has each channel's end interrupt call, with the
 * channel's handle as arg. it disables the channel, counts the transfer's
 * end and clears the interrupt. then it calls the channel's callback with
 * its argument, unless the callback is null. every interrupt is masked
 * while it runs */
void syG2DmaEndIntrruptHandler(void *arg);

#endif
