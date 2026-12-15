/* a second declaration of ADX's disc streams, which nothing includes.
 * sofdec.h declares the streams adx_stms.c defines. its ADXSTM, reading
 * state and ADXSTM_GetFad differ from these. nothing defines the two
 * ADXT_Setup calls here, the openers that take a dir, ADXSTM_GetFileLen or
 * ADXSTM_GetCvdfsStat */
#ifndef ADX_STMC_H
#define ADX_STMC_H
#include <sg_xpt.h>
#include <sj.h>

typedef struct _adxstm_obj *ADXSTM;

#define ADXSTM_STAT_STOP 1
#define ADXSTM_STAT_READING 2
#define ADXSTM_STAT_READEND 3
#define ADXSTM_STAT_ERROR 4

#define ADXSTM_OBJ_MAX 32
#define ADXSTM_FNAME_MAX 40

void ADXT_SetupRtimeNumStm(Sint32 num);
void ADXT_SetupNrmlNumStm(Sint32 num);

Sint32 ADXSTM_Init(void);
void ADXSTM_Reset(void);
void ADXSTM_Finish(void);

ADXSTM ADXSTM_OpenFileRangeEx(char *fname, void *dir, Sint32 ofst, Sint32 nsct,
                              SJ sj);
ADXSTM ADXSTM_OpenFileRangeExRt(char *fname, void *dir, Sint32 ofst,
                                Sint32 nsct, SJ sj);
ADXSTM ADXSTM_OpenFnameEx(char *fname, void *dir, SJ sj);
ADXSTM ADXSTM_OpenFname(char *fname, SJ sj);
ADXSTM ADXSTM_OpenFileRange(char *fname, Sint32 ofst, Sint32 nsct, SJ sj);
void ADXSTM_Close(ADXSTM stm);
Sint32 ADXSTM_GetStat(ADXSTM stm);
Sint32 ADXSTM_Seek(ADXSTM stm, Sint32 sct);
Sint32 ADXSTM_Tell(ADXSTM stm);
Sint32 ADXSTM_Start(ADXSTM stm);
void ADXSTM_Stop(ADXSTM stm);
void ADXSTM_EntryEosFunc(ADXSTM stm, void (*func)(void *obj), void *obj);
void ADXSTM_SetEos(ADXSTM stm, Sint32 eossct);
void ADXSTM_ExecServer(void);
Sint32 ADXSTM_GetCurOfst(ADXSTM stm, Sint32 *ofst);
Sint32 ADXSTM_GetBufSize(ADXSTM stm, Sint32 *bufsize, Sint32 *rdsize);
Sint32 ADXSTM_SetBufSize(ADXSTM stm, Sint32 bufsize, Sint32 rdsize);
SJ ADXSTM_GetSj(ADXSTM stm);
Sint32 ADXSTM_SetReqRdSize(ADXSTM stm, Sint32 nsct);
void ADXSTM_EntryErrFunc(void);
Sint32 ADXSTM_GetFileLen(ADXSTM stm);
void ADXSTM_GetCvdfsStat(ADXSTM stm, Sint32 *stat);
Sint32 ADXSTM_GetFad(void *unused, Sint32 *fad);
Sint32 ADXSTM_GetFsizeSct(char *fname, Sint32 *fnsct);
Sint32 ADXSTM_GetFsizeByte(char *fname, Sint32 *fsize);

#endif
