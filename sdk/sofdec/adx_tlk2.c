/* the starts of ADX talk's players from the disc and from memory */
/* @bug a failed start here unlocks ADX's critical section twice. a start fails
 * when it can't open its disc stream or create its memory joint. the depth then
 * stays one too low, and a lock with none held masks nothing until
 * ADXCRS_Init */
#include <sg_xpt.h>
#include <sj.h>
#include <sofdec.h>

/* the bytes ADXT_StartMem and ADXT_StartMemIdx give a memory joint, since
 * neither knows its data's length */
#define ADXT_MAX_DATASIZE 0x40000000

#define ADX_SWAP32(x)                                                          \
    ((((x) >> 24) & 0xff) | (((x) >> 8) & 0xff00) | (((x) << 8) & 0xff0000) |  \
     ((x) << 24))

/* an ACX archive's header, in big-endian words: the file count at ACX_NFILE,
 * and file no's offset from the archive at ACX_OFST(no) */
#define ACX_NFILE 1
#define ACX_OFST(no) (((no) + 1) * 2)

void ADXT_StartMem2(ADXT adxt, void *adxdat, Sint32 datlen);

void ADXT_StartAfs(ADXT adxt, Sint32 patid, Sint32 fid)
{
    Sint32 ofst;
    Sint32 nsct;

    ADXT_Stop(adxt);
    ADXCRS_Lock();
    ADXF_GetFileRange(patid, fid, &ofst, &nsct);
    if ((adxt->stm = ADXSTM_OpenRange(ofst, nsct, adxt->sjf)) == NULL) {
        ADXCRS_Unlock();
        ADXERR_CallErrFunc("E8101202: can't open %d, %d (ADXT_StartAfs)\n",
                           patid, fid);
    } else {
        adxt_start_stm(adxt);
        adxt->scan_next = 0;
    }
    ADXCRS_Unlock();
}

void ADXT_StartFname(ADXT adxt, char *fname)
{
    ADXT_Stop(adxt);
    ADXCRS_Lock();
    if ((adxt->stm = ADXSTM_OpenFname(fname, adxt->sjf)) == NULL) {
        ADXCRS_Unlock();
        ADXERR_CallErrFunc("E8101205: can't open '%s' (ADXT_StartFname)",
                           fname);
    } else {
        adxt_start_stm(adxt);
        adxt->scan_next = 0;
    }
    ADXCRS_Unlock();
}

void ADXT_StartMem(ADXT adxt, void *adxdat)
{
    ADXT_StartMem2(adxt, adxdat, ADXT_MAX_DATASIZE);
}

/* play the datlen bytes at adxdat. the player borrows them until ADXT_Stop,
 * another start, or ADXT_Destroy */
void ADXT_StartMem2(ADXT adxt, void *adxdat, Sint32 datlen)
{
    SJ sj;

    ADXT_Stop(adxt);
    ADXCRS_Lock();
    sj = SJMEM_Create(adxdat, datlen);
    if (sj == NULL) {
        ADXCRS_Unlock();
        ADXERR_CallErrFunc("E8101207: can't create sj (ADXT_StartMem)\n");
    } else {
        adxt_start_sj(adxt, sj);
        adxt->pmode = ADXT_PMODE_MEM;
        adxt->scan_next = 0;
    }
    ADXCRS_Unlock();
}

void ADXT_StartMemIdx(ADXT adxt, void *acx, Sint32 no)
{
    Sint32 *idx = acx;
    char *top = acx;
    Sint32 ofst;
    char *adr;
    SJ sj;

    ADXT_Stop(adxt);
    if (no >= ADX_SWAP32(idx[ACX_NFILE]) || no < 0) {
        return;
    }
    ADXCRS_Lock();
    ofst = ADX_SWAP32(idx[ACX_OFST(no)]);
    adr = top + ofst;
    sj = SJMEM_Create(adr, ADXT_MAX_DATASIZE);
    if (sj == NULL) {
        ADXCRS_Unlock();
        ADXERR_CallErrFunc("E8101207: can't create sj (ADXT_StartMemIdx)");
    } else {
        adxt_start_sj(adxt, sj);
        adxt->pmode = ADXT_PMODE_MEM;
        adxt->scan_next = 0;
    }
    ADXCRS_Unlock();
}
