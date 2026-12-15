/* the sound library's stream calls, under the names the middleware calls
 * them by */
#ifndef SD_MW_H
#define SD_MW_H
#include <sg_sd.h>
#include <sg_xpt.h>

/* each call from here to sdPstmStopMw makes the stream call named without
 * Mw. it passes its arguments on and returns the result. it reports no
 * failure itself: the stream call has */
SDE_ERR sdPstmClosePortMw(SDPSTM handle);
SDE_ERR sdPstmGetCurAdrMw(SDPSTM handle, const Sint8 target_slot,
                          Sint32 *cur_smp_adr);
SDE_ERR sdPstmResetPrmMw(SDPSTM handle, const Sint8 target_slot);
SDE_ERR sdPstmSetDrctLevMw(SDPSTM handle, const Sint8 target_slot,
                           const Sint8 drct_lev);
SDE_ERR sdPstmSetFxChMw(SDPSTM handle, const Sint8 target_slot,
                        const Sint8 fx_in_ch, const Sint8 fx_base_lev);
SDE_ERR sdPstmSetPanMw(SDPSTM handle, const Sint8 target_slot, const Sint8 pan,
                       const Sint32 fade_time);
SDE_ERR sdPstmSetPitchMw(SDPSTM handle, const Sint8 target_slot,
                         const Sint16 pitch, const Sint32 fade_time);
SDE_ERR sdPstmSetVolMw(SDPSTM handle, const Sint8 target_slot, const Sint8 vol,
                       const Sint32 fade_time);
SDE_ERR sdPstmStopMw(SDPSTM handle);
/* the same for sdPstmSetUseSlotNum, whose name it doesn't share */
SDE_ERR sdPstmSetUseChMw(SDPSTM handle, const Sint8 use_slot_num);
/* open a stream port as sdPstmOpenPort does, with its own copy of that
 * call's code */
/* @bug sdPstmOpenPortMw reports a failure to sdSysErrTrap as
 * sdPstmOpenPort's, not its own */
SDE_ERR sdPstmOpenPortMw(SDPSTM *handle, const Sint8 use_slot_num, ...);
/* call sdPstmPlay and return its result. a failure reaches sdSysErrTrap
 * twice: as sdPstmPlay's, then as this call's. priority is unread */
SDE_ERR sdPstmPlayMw(SDPSTM handle, const SDE_PCM_TYPE pcm_type,
                     const Uint16 freq, const Sint8 priority);
/* call sdPstmSetBasePrm with no filter: a base_filter_lev of
 * SDD_PSTM_PORT_SLOT_FILTER_THROUGH and a base_filter_q of 0. base_pan is
 * signed, with 0 the middle. the call passes on base_pan / 2 +
 * SD_PSTM_BASE_PAN_CENTER, the quotient rounded toward 0 */
SDE_ERR sdPstmSetBasePrmMw(SDPSTM handle, const Sint8 target_slot,
                           const Sint8 base_vol, const Sint8 base_pan,
                           const Sint8 fx_in_ch, const Sint8 base_fx_lev,
                           const Sint8 base_drct_lev);

#endif
