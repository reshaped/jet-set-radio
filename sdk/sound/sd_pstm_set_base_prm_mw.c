#include <sd_mw.h>
#include <sd_work.h>
#include <sg_sd.h>
#include <sg_xpt.h>

SDE_ERR sdPstmSetBasePrmMw(SDPSTM handle, const Sint8 target_slot,
                           const Sint8 base_vol, const Sint8 base_pan,
                           const Sint8 fx_in_ch, const Sint8 base_fx_lev,
                           const Sint8 base_drct_lev)
{
    register Sint8 pan = (base_pan / 2) + SD_PSTM_BASE_PAN_CENTER;

    return sdPstmSetBasePrm(handle, target_slot, base_vol, pan, fx_in_ch,
                            base_fx_lev, base_drct_lev,
                            SDD_PSTM_PORT_SLOT_FILTER_THROUGH, 0);
}
