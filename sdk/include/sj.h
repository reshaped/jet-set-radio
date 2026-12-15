/* CRI's stream joints, SJ 5.53. a joint passes bytes from a writer to a
 * reader as chunks on its lines */
#ifndef SJ_H
#define SJ_H
#include <sg_xpt.h>

/* the two lines every joint has. the free line holds the room a writer
 * takes, and the data line the bytes a reader takes. a writer puts the room
 * it has filled on the data line. a reader puts the bytes it has used on
 * the free line */
#define SJ_LIN_FREE 0
#define SJ_LIN_DATA 1

/* what a joint passes its error function. the library's joints pass only
 * SJ_ERR_PRM, for a line or a chunk that a call can't take */
#define SJ_ERR_INTERNAL (-2)
#define SJ_ERR_PRM (-3)

#ifndef UUID_DEFINED
#define UUID_DEFINED
typedef struct _UUID {
    Uint32 Data1;
    Uint16 Data2;
    Uint16 Data3;
    Uint8 Data4[8];
} UUID;
#endif

/* a chunk: len bytes at data, taken from one of a joint's lines. an empty
 * chunk has a len of 0 */
typedef struct {
    char *data;
    Sint32 len;
} SJCK;

/* a stream joint. each kind's record begins with one, and vtbl holds the
 * kind's calls */
typedef struct {
    struct _sj_vtbl *vtbl;
} SJ_OBJ;
typedef SJ_OBJ *SJ;

/* a kind's calls. id is a line. a call given an id that is no line of the
 * joint's passes SJ_ERR_PRM to the error function. QueryInterface, AddRef
 * and Release are null in each kind's table.
 *
 * Destroy frees the joint, and leaves the memory it was created over to
 * the caller. GetUuid returns the UUID of the joint's kind. Reset puts each
 * line as it was when the joint was created.
 *
 * GetChunk takes up to nbyte bytes from the front of line id as *ck. with
 * none to take, ck->len is 0. UngetChunk puts *ck back at the line's front,
 * and PutChunk adds *ck at its back. a ring buffer joint's and a general
 * joint's two ignore an empty chunk. they ignore one with a null data too.
 *
 * GetNumData returns the bytes line id holds. IsGetChunk removes nothing
 * from the line. it returns 1 if GetChunk would give all nbyte bytes, else
 * 0. *rbyte gets the bytes GetChunk would give, or from a general joint the
 * front chunk's len.
 *
 * EntryErrFunc sets the function that takes the joint's errors, and the
 * obj it is passed. the function a new joint has never returns */
typedef struct _sj_vtbl {
    void (*QueryInterface)();
    void (*AddRef)();
    void (*Release)();
    void (*Destroy)(SJ sj);
    UUID *(*GetUuid)(SJ sj);
    void (*Reset)(SJ sj);
    void (*GetChunk)(SJ sj, Sint32 id, Sint32 nbyte, SJCK *ck);
    void (*UngetChunk)(SJ sj, Sint32 id, SJCK *ck);
    void (*PutChunk)(SJ sj, Sint32 id, SJCK *ck);
    Sint32 (*GetNumData)(SJ sj, Sint32 id);
    Sint32 (*IsGetChunk)(SJ sj, Sint32 id, Sint32 nbyte, Sint32 *rbyte);
    void (*EntryErrFunc)(SJ sj, void (*func)(void *obj, Sint32 ecode),
                         void *obj);
} SJ_IF;

#define SJ_Destroy(sj) (*(sj)->vtbl->Destroy)(sj)
#define SJ_Reset(sj) (*(sj)->vtbl->Reset)(sj)
#define SJ_GetNumData(sj, id) (*(sj)->vtbl->GetNumData)((sj), (id))

/* split *ck after its first nbyte bytes, or at its end if it is shorter.
 * *ck1 gets the first part and *ck2 the rest. an empty *ck2 has a null
 * data. ck1 and ck2 must differ, and either may be ck */
void SJ_SplitChunk(SJCK *ck, Sint32 nbyte, SJCK *ck1, SJCK *ck2);
/* nothing defines or calls mwSjSplitChunk */
void mwSjSplitChunk(SJCK *ck, Sint32 nbyte, SJCK *ck1, SJCK *ck2);

/* ring buffer joints. a joint's ring is the bsize bytes at buf. the xsize
 * bytes after the ring repeat its first xsize. so a chunk may pass the
 * ring's end by up to xsize bytes. PutChunk on the data line keeps the two
 * copies alike. it copies a chunk's bytes in the ring's first xsize to the
 * same place past the end. it copies the chunk's bytes past the end to the
 * ring's start.
 *
 * a new joint's free line is the whole ring. UngetChunk takes only a chunk
 * that ends at the line's front. the chunk last taken from the line ends
 * there. so does the second part SJ_SplitChunk makes of it. for any
 * other chunk UngetChunk passes SJ_ERR_PRM to the error function.
 *
 * pairs of SJRBF_Init and SJRBF_Finish nest, and the outermost of each
 * frees every joint. SJRBF_Create returns null when every joint is in use.
 * the three getters return the buf, bsize and xsize sj was created with */
void SJRBF_Init(void);
void SJRBF_Finish(void);
SJ SJRBF_Create(char *buf, Sint32 bsize, Sint32 xsize);
char *SJRBF_GetBufPtr(SJ sj);
Sint32 SJRBF_GetBufSize(SJ sj);
Sint32 SJRBF_GetXtrSize(SJ sj);

/* memory joints. a new joint's data line is the bsize bytes at data, which
 * a reader takes once through. its free line is always empty, and PutChunk
 * does nothing. SJMEM_Create returns null when every joint is in use.
 *
 * sj_mem_jgr.c is the one build of sj_mem.c that the programs link. in it,
 * pairs of SJMEM_Init and SJMEM_Finish nest, and the outermost of each
 * frees every joint */
void SJMEM_Init(void);
SJ SJMEM_Create(char *data, Sint32 bsize);

#define SJ_GetChunk(sj, id, nbyte, ck)                                         \
    (*(sj)->vtbl->GetChunk)(sj, id, nbyte, ck)
#define SJ_UngetChunk(sj, id, ck) (*(sj)->vtbl->UngetChunk)(sj, id, ck)
#define SJ_PutChunk(sj, id, ck) (*(sj)->vtbl->PutChunk)(sj, id, ck)

/* general joints. a joint has four lines, 0 to 3. each is a list of the
 * chunks put on it, and starts empty. each chunk on a list takes 16 bytes
 * of work. so the lines hold at most wksize / 16 chunks in all. with no room
 * left there, PutChunk and UngetChunk drop the chunk, and pass SJ_ERR_PRM to
 * the error function.
 *
 * in SJUNI_MODE_SEPA a chunk stays whole. GetChunk then gives an empty
 * chunk when the front one is longer than nbyte. in SJUNI_MODE_JOIN,
 * PutChunk joins a chunk that starts where the line's back chunk ends to
 * that chunk. UngetChunk joins a chunk that ends where the front chunk
 * starts to that chunk. GetChunk then splits a front chunk longer than
 * nbyte.
 *
 * pairs of SJUNI_Init and SJUNI_Finish nest, and the outermost of each
 * frees every joint. SJUNI_Create returns null when every joint is in use.
 * SJUNI_GetNumChunk returns the chunks on line id. id must be 0 to 3, which
 * it doesn't check, unlike the kind's calls. SJUNI_GetNumChainPool returns
 * the chunks work has room left for */
#define SJUNI_MODE_SEPA 0
#define SJUNI_MODE_JOIN 1
void SJUNI_Init(void);
void SJUNI_Finish(void);
SJ SJUNI_Create(Sint32 mode, char *work, Sint32 wksize);
Sint32 SJUNI_GetNumChunk(SJ sj, Sint32 id);
Sint32 SJUNI_GetNumChainPool(SJ sj);

#endif
