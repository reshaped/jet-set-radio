#ifndef JGR_SOUND_DRIVER_H
#define JGR_SOUND_DRIVER_H

/* sg_sd.h's handle types, declared again for the game. SoundTransferCallback is
 * the library's SD_MEMBLK_CALLBACK_FUNC, and SOUND_TRANSFER_SYNC its
 * SDD_MEMBLK_SYNC_FUNC, which a block takes in place of a callback */
typedef struct SDS_PORT_REF *SDHANDLE;
typedef SDHANDLE *SDSHOT;
typedef SDHANDLE *SDMIDI;
typedef struct SDS_MEMBLK *SDMEMBLK;
typedef void (*SoundTransferCallback)(void *arg);
#define SOUND_TRANSFER_SYNC ((SoundTransferCallback)(-1))

/* sdBankDownload copies the whole block into the bank, which must hold it.
 * sdDrvInit clears sound memory, then starts the driver the block holds.
 * sdLibInit ignores its arguments */
int sdBankDownload(SDMEMBLK block, unsigned type, signed char bank);
int sdDrvInit(SDMEMBLK block);
int sdLibInit(void *work, int blocks, int commands);

/* a block borrows the size bytes at data until its transfer finishes */
int sdMemBlkCreate(SDMEMBLK *block);
int sdMemBlkDestroy(SDMEMBLK block);
int sdMemBlkGetStat(SDMEMBLK handle, unsigned *stat);
int sdMemBlkSetPrm(SDMEMBLK block, const void *data, int size,
                   SoundTransferCallback callback, const void *arg);

/* how blocks travel to sound memory, the library's SDE_MEMBLK_TRANSFER_MODE_CPU
 * and SDE_MEMBLK_TRANSFER_MODE_DMA. sdMemBlkSetTransferMode first waits for
 * every block in transfer */
enum { SOUND_TRANSFER_CPU, SOUND_TRANSFER_DMA };
int sdMemBlkSetTransferMode(int mode);
int sdMidiClosePort(SDMIDI handle);
int sdMidiOpenPort(SDMIDI *handle);
int sdMultiUnitDownload(SDMEMBLK block);
int sdShotClosePort(SDSHOT handle);
int sdShotOpenPort(SDSHOT *handle);

/* volume is 0 to 15, and mode is PAN_MONO or PAN_STEREO */
int sdSndSetMasterVol(signed char volume);
int sdSndSetPanMode(int mode);

/* sdSysServer passes queued commands on to the driver, and sound_vsync runs it
 * at each vertical blank. sdSysSetSlotMax's three limits may total at most the
 * chip's 64 slots */
int sdSysFinish(void);
int sdSysServer(void);
int sdSysSetSlotMax(int midi, int shot, int stream);

#endif
