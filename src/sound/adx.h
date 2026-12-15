#ifndef JGR_SOUND_ADX_H
#define JGR_SOUND_ADX_H

typedef struct _adx_talk *ADXT;

/* ADXT_GetStat's states, sofdec.h's ADXT_STAT_STOP through ADXT_STAT_PLAYEND. a
 * stream in ADX_DECODED has decoded to its end and is still playing */
enum {
    ADX_STOPPED,
    ADX_READING_HEADER,
    ADX_HEADER_READY,
    ADX_PLAYING,
    ADX_DECODED,
    ADX_ENDED
};

/* the handle borrows the size bytes at work until ADXT_Destroy */
ADXT ADXT_Create(int channels, void *work, int size);
void ADXT_Destroy(ADXT handle);
void ADXT_EntryFname(ADXT handle, char *name);
void ADXT_Finish(void);

/* ADXT_GetNumSmpl is the stream's length in samples, and 0 before
 * ADX_HEADER_READY. ADXT_GetNumStm counts the files in the seamless queue */
int ADXT_GetNumSmpl(ADXT handle);
int ADXT_GetNumStm(ADXT handle);
int ADXT_GetOutPan(ADXT handle, int channel);
int ADXT_GetOutVol(ADXT handle);
int ADXT_GetStat(ADXT handle);

/* the playback time is *count / *scale seconds */
void ADXT_GetTime(ADXT handle, int *count, int *scale);
void ADXT_Init(void);
int ADXT_IsIbufSafety(ADXT handle);
int ADXT_IsReadyPlayStart(ADXT handle);
void ADXT_Pause(ADXT handle, int paused);
void ADXT_SetAutoRcvr(ADXT handle, int mode);

/* channel 0 is a stereo stream's left, and channel 1 its right */
void ADXT_SetOutPan(ADXT handle, int channel, int pan);
void ADXT_SetOutVol(ADXT handle, int volume);

/* minimum counts 2048-byte disc sectors */
void ADXT_SetReloadSct(ADXT handle, int minimum);
void ADXT_SetSeamlessLpFlg(ADXT handle, int flag);
void ADXT_SetWaitPlayStart(ADXT handle, int wait);

/* ADXT_StartSeamless plays the files ADXT_EntryFname queued, in order */
void ADXT_StartAfs(ADXT handle, int partition, int id);
void ADXT_StartFname(ADXT handle, char *name);
void ADXT_StartSeamless(ADXT handle);
void ADXT_Stop(ADXT handle);

#endif
