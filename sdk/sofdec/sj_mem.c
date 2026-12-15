/* CRI's memory joints: stream joints whose data line is the unread rest of a
 * caller's buffer. a joint's free line is always empty */
#include <machine.h>
#include <sg_xpt.h>
#include <sj.h>
#include <string.h>

#define SJMEM_MAX 32

typedef struct {
    SJ_OBJ sj;
    Sint32 used;
    UUID *uuid;
    Sint32 rest; /* the bytes the data line holds */
    Sint32 pos; /* the data line's front, in bytes from buf */
    char *buf;
    Sint32 bsize;
    void (*err_func)(void *obj, Sint32 ecode);
    void *err_obj;
} SJMEM_OBJ;
typedef SJMEM_OBJ *SJMEM;

void SJMEM_Finish(void);
void SJMEM_Destroy(SJ sj);
UUID *SJMEM_GetUuid(SJ sj);
void SJMEM_EntryErrFunc(SJ sj, void (*func)(void *obj, Sint32 ecode),
                        void *obj);
void SJMEM_Reset(SJ sj);
Sint32 SJMEM_GetNumData(SJ sj, Sint32 id);
void SJMEM_GetChunk(SJ sj, Sint32 id, Sint32 nbyte, SJCK *ck);
void SJMEM_PutChunk(SJ sj, Sint32 id, SJCK *ck);
void SJMEM_UngetChunk(SJ sj, Sint32 id, SJCK *ck);
Sint32 SJMEM_IsGetChunk(SJ sj, Sint32 id, Sint32 nbyte, Sint32 *rbyte);
char *SJMEM_GetBufPtr(SJ sj);
Sint32 SJMEM_GetBufSize(SJ sj);
Sint32 SJMEM_Lock(SJ sj);
void SJMEM_Unlock(SJ sj, Sint32 mask);
void SJMEM_Error(void *obj, Sint32 ecode);

static const UUID sjmem_uuid = {
    0xdd9eee41,
    0x1679,
    0x11d2,
    {0x93, 0x6c, 0x00, 0x60, 0x08, 0x94, 0x48, 0xbc}};
SJ_IF sjmem_vtbl = {NULL,
                    NULL,
                    NULL,
                    SJMEM_Destroy,
                    SJMEM_GetUuid,
                    SJMEM_Reset,
                    SJMEM_GetChunk,
                    SJMEM_UngetChunk,
                    SJMEM_PutChunk,
                    SJMEM_GetNumData,
                    SJMEM_IsGetChunk,
                    SJMEM_EntryErrFunc};
/* the SJMEM_Init calls not yet matched by SJMEM_Finish. without SJMEM_JGR,
 * SJMEM_Init counts a call only while the count is 0 or less */
Sint32 sjmem_init_cnt = 0;
SJMEM_OBJ sjmem_obj[SJMEM_MAX];

/* mask every interrupt, and return the mask it replaced for SJMEM_Unlock.
 * the lock is the same for every joint: sj goes unread */
Sint32 SJMEM_Lock(SJ sj)
{
    Sint32 mask = get_imask();

    set_imask(IMASK_ALL);
    return mask;
}

void SJMEM_Unlock(SJ sj, Sint32 mask)
{
    set_imask(mask);
}

/* a new joint's error function, which never returns */
void SJMEM_Error(void *obj, Sint32 ecode)
{
    for (;;) {
    }
}

#ifdef SJMEM_JGR
void SJMEM_Init(void)
{
    if (sjmem_init_cnt == 0) {
        memset(sjmem_obj, 0, sizeof(sjmem_obj));
    }
    sjmem_init_cnt++;
}

void SJMEM_Finish(void)
{
    sjmem_init_cnt--;
    if (sjmem_init_cnt == 0) {
        memset(sjmem_obj, 0, sizeof(sjmem_obj));
    }
}
#else
void SJMEM_Init(void)
{
    if (sjmem_init_cnt <= 0) {
        sjmem_init_cnt++;
        memset(sjmem_obj, 0, sizeof(sjmem_obj));
    }
}

void SJMEM_Finish(void)
{
    sjmem_init_cnt--;
    if (sjmem_init_cnt <= 0) {
    }
}

#endif

SJ SJMEM_Create(char *data, Sint32 bsize)
{
    int i;
    SJMEM sjmem;

    for (i = 0; i < SJMEM_MAX; i++) {
        if (sjmem_obj[i].used == false) {
            break;
        }
    }
    if (i == SJMEM_MAX) {
        return NULL;
    }
    sjmem = &sjmem_obj[i];
    sjmem->used = true;
    sjmem->sj.vtbl = &sjmem_vtbl;
    sjmem->buf = data;
    sjmem->bsize = bsize;
    sjmem->uuid = (UUID *)&sjmem_uuid;
    sjmem->err_func = SJMEM_Error;
    sjmem->err_obj = sjmem;
    SJMEM_Reset(&sjmem->sj);
    return &sjmem->sj;
}

void SJMEM_Destroy(SJ sj)
{
    SJMEM sjmem = (SJMEM)sj;

    if (sjmem != NULL) {
        memset(sjmem, 0, sizeof(*sjmem));
        sjmem->used = false;
    }
}

UUID *SJMEM_GetUuid(SJ sj)
{
    return ((SJMEM)sj)->uuid;
}

void SJMEM_EntryErrFunc(SJ sj, void (*func)(void *obj, Sint32 ecode), void *obj)
{
    SJMEM sjmem = (SJMEM)sj;

    sjmem->err_func = func;
    sjmem->err_obj = obj;
}

void SJMEM_Reset(SJ sj)
{
    SJMEM sjmem = (SJMEM)sj;

    sjmem->rest = sjmem->bsize;
    sjmem->pos = 0;
}

Sint32 SJMEM_GetNumData(SJ sj, Sint32 id)
{
    SJMEM sjmem = (SJMEM)sj;

    if (id == SJ_LIN_DATA) {
        return sjmem->rest;
    }
    if (id == SJ_LIN_FREE) {
        return 0;
    }
    if (sjmem->err_func != NULL) {
        sjmem->err_func(sjmem->err_obj, SJ_ERR_PRM);
    }
    return 0;
}

void SJMEM_GetChunk(SJ sj, Sint32 id, Sint32 nbyte, SJCK *ck)
{
    SJMEM sjmem = (SJMEM)sj;
    Sint32 rest;
    Sint32 mask;

    mask = SJMEM_Lock((SJ)sjmem);
    if (id == SJ_LIN_FREE) {
        ck->len = 0;
        ck->data = NULL;
    } else if (id == SJ_LIN_DATA) {
        rest = sjmem->rest;
        ck->len = rest < nbyte ? rest : nbyte;
        ck->data = sjmem->buf + sjmem->pos;
        sjmem->pos += ck->len;
        sjmem->rest -= ck->len;
    } else {
        ck->len = 0;
        ck->data = NULL;
        if (sjmem->err_func != NULL) {
            sjmem->err_func(sjmem->err_obj, SJ_ERR_PRM);
        }
    }
    SJMEM_Unlock((SJ)sjmem, mask);
}

/* putting a chunk on either line changes nothing. the joint's bytes are the
 * caller's buffer, and none of them is ever free */
void SJMEM_PutChunk(SJ sj, Sint32 id, SJCK *ck)
{
    SJMEM sjmem = (SJMEM)sj;
    Sint32 mask;

#ifdef SJMEM_JGR
    if (ck->len <= 0 || ck->data == NULL) {
        return;
    }
#endif
    mask = SJMEM_Lock((SJ)sjmem);

    if (id == SJ_LIN_FREE) {
    } else if (id == SJ_LIN_DATA) {
    } else {
        ck->len = 0;
        ck->data = NULL;
        if (sjmem->err_func != NULL) {
            sjmem->err_func(sjmem->err_obj, SJ_ERR_PRM);
        }
    }
    SJMEM_Unlock((SJ)sjmem, mask);
}

/* a chunk put back on the data line must end at the line's front. the front
 * moves back by the chunk's len, no further than buf, before the check. any
 * other chunk goes to the error function as SJ_ERR_PRM */
void SJMEM_UngetChunk(SJ sj, Sint32 id, SJCK *ck)
{
    SJMEM sjmem = (SJMEM)sj;
    Sint32 mask;

#ifdef SJMEM_JGR
    if (ck->len <= 0 || ck->data == NULL) {
        return;
    }
#endif
    mask = SJMEM_Lock((SJ)sjmem);

    if (id == SJ_LIN_FREE) {
        if (sjmem->err_func != NULL) {
            sjmem->err_func(sjmem->err_obj, SJ_ERR_PRM);
        }
    } else if (id == SJ_LIN_DATA) {
        Sint32 offset;
        Sint32 pos = sjmem->pos - ck->len;

        pos = pos <= 0 ? 0 : pos;
        sjmem->pos = pos;
        sjmem->rest = sjmem->bsize < sjmem->rest + ck->len
                          ? sjmem->bsize
                          : sjmem->rest + ck->len;
        offset = ck->data - sjmem->buf;
        if (pos != offset && sjmem->err_func != NULL) {
            sjmem->err_func(sjmem->err_obj, SJ_ERR_PRM);
        }
    } else {
        ck->len = 0;
        ck->data = NULL;
        if (sjmem->err_func != NULL) {
            sjmem->err_func(sjmem->err_obj, SJ_ERR_PRM);
        }
    }
    SJMEM_Unlock((SJ)sjmem, mask);
}

Sint32 SJMEM_IsGetChunk(SJ sj, Sint32 id, Sint32 nbyte, Sint32 *rbyte)
{
    SJMEM sjmem = (SJMEM)sj;
    Sint32 len;
    Sint32 mask = SJMEM_Lock((SJ)sjmem);

    if (id == SJ_LIN_FREE) {
        len = 0;
    } else if (id == SJ_LIN_DATA) {
        len = sjmem->rest < nbyte ? sjmem->rest : nbyte;
    } else {
        len = 0;
        if (sjmem->err_func != NULL) {
            sjmem->err_func(sjmem->err_obj, SJ_ERR_PRM);
        }
    }
    *rbyte = len;
    SJMEM_Unlock((SJ)sjmem, mask);
    return len == nbyte;
}

char *SJMEM_GetBufPtr(SJ sj)
{
    return ((SJMEM)sj)->buf;
}

Sint32 SJMEM_GetBufSize(SJ sj)
{
    return ((SJMEM)sj)->bsize;
}
