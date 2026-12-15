#include <sd_work.h>

union sd_module_refs sdgModuleRef;
struct sd_pstm_port_ext sdgPstmPortExtRef[SD_PSTM_PORT_NUM];
Uint8 sdgGlobalWrk[sizeof(struct sd_work) + SD_BUFFER_ALIGN];
struct sd_memblk sdgMemBlk[SDD_MEMBLK_HANDLE_NUM];
struct sd_memblk_queue_entry sdgMemBlkQueue[SDD_MEMBLK_QUEUE_NUM];
Uint8 sdgHostCmdPrimBuf[SD_BATCH_MAX * sizeof(struct sd_driver_cmd) +
                        SD_BUFFER_ALIGN];
struct sd_host_cmd_entry sdgHostCmd2ndBuf[SD_HOST_CMD_QUEUE_NUM];
Uint8 sdgPstmLinearMute[0x1000];
Uint8 sdgPstmAdpcmMute[0x1000];
