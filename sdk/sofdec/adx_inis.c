#include <mw_rna.h>
#include <sg_chain.h>
#include <sj.h>
#include <sofdec.h>
#include <string.h>

#define SERVER_PRIORITY 0x70

void SJUNI_Init(void);
void SJUNI_Finish(void);
void SJMEM_Finish(void);
void ADXF_Finish(void);
void ADXERR_Finish(void);
void LSC_Init(void);
void LSC_Finish(void);

char adxt_obj_mark[] = "MARK:adxt_obj";
ADX_TALK adxt_obj[ADXT_MAX_OBJ] = {0};
SYCHAIN adxt_chain = 0;
Sint32 adxt_vsync_svr_flag = true;
Sint32 adxt_init_cnt = 0;

void ADXT_ConfigVsyncSvr(Sint32 flag)
{
    adxt_vsync_svr_flag = flag;
}

void adxt_rna_error(void *obj, const char *msg)
{
    ADXERR_CallErrFunc("%s", msg);
}

void ADXT_Init(void)
{
    if (adxt_init_cnt == 0) {
        ADXCRS_Init();
        ADXCRS_Lock();
        SJUNI_Init();
        SJRBF_Init();
        SJMEM_Init();
        ADXERR_Init();
        ADXSTM_Init();
        ADXSJD_Init();
        ADXF_Init();
        ADXRNA_Init();
        mwRnaEntryErrFunc(adxt_rna_error, NULL);
        memset(adxt_obj, 0, sizeof(adxt_obj));
        LSC_Init();
        if (adxt_vsync_svr_flag == true) {
            adxt_chain = syChainAddHandler(SYD_CHAIN_EVENT_IML6_VBLANK,
                                           (void (*)(void *))ADXT_ExecServer,
                                           SERVER_PRIORITY, NULL);
        }
        ADXCRS_Unlock();
    }
    adxt_init_cnt++;
}

void ADXT_Reset(void)
{
    adxt_init_cnt = 0;
    ADXT_Init();
}

void ADXT_Finish(void)
{
    adxt_init_cnt--;
    if (adxt_init_cnt == 0) {
        ADXCRS_Lock();
        if (adxt_chain != 0) {
            syChainDeleteHandler(adxt_chain);
            adxt_chain = 0;
        }
        LSC_Finish();
        ADXCRS_Unlock();
        ADXRNA_Finish();
        ADXCRS_Lock();
        ADXF_Finish();
        ADXSJD_Finish();
        ADXSTM_Finish();
        ADXERR_Finish();
        SJMEM_Finish();
        SJRBF_Finish();
        SJUNI_Finish();
        ADXCRS_Unlock();
    }
}
