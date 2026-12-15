#ifndef JGR_ADX_FS_H
#define JGR_ADX_FS_H

#include <sofdec.h>

#define ADXF_OBJ_MAX 16
#define ADXF_PART_MAX 256
#define ADXF_CMD_HSTRY_MAX 256
#define ADXF_CMD_NUM_MAX 16

/* an open file, which starts at frame address fad. skpos is the read position,
 * in sectors from fad */
typedef struct adxf_obj {
    /* a read's end destroys sj unless sjflag is set. ADXF_ReadSj32 sets
     * sjflag, and ADXF_ReadNw32 clears it */
    Sint8 used, stat, sjflag, rsv;
    ADXSTM stm;
    SJ sj; /* the joint ADXF_ReadNw32 makes over buf's bsize bytes */
    Sint32 fad, fsize_sct, fsize_byte, skpos;
    /* a read takes rqnsct sectors from rdstpos through stm. rdnsct counts the
     * sectors it has read */
    Sint32 rdstpos, rqnsct, rdnsct;
    void *buf;
    Sint32 bsize;
} ADXF_OBJ;
typedef ADXF_OBJ *ADXF;

/* a partition's table, at the start of the caller's ptinfo, for the archive
 * at frame address top. a loaded archive's table goes on with Uint16s: the
 * first file's offset, then each file's size, in sectors. an added archive's
 * goes on with an ADXF_ENTRY for each file it overrides. next is the table an
 * added archive overlays. size counts the bytes of this table and of each
 * under it */
typedef struct adxf_ptinfo {
    struct adxf_ptinfo *next;
    Sint32 size, top, nfile;
    Uint16 nentry;
    Sint8 type, rsv;
} ADXF_PTINFO;

typedef struct {
    Uint8 cmdid, fg;
    Uint16 ncall;
    Sint32 prm[3];
} ADXF_CMD_HSTRY;

extern ADXF_OBJ adxf_obj[ADXF_OBJ_MAX];
extern ADXF_PTINFO *adxf_ptinfo[ADXF_PART_MAX];
/* ADXF_SetOcbiSw's switch. while it is TRUE, ADXF_ReadNw32 drops its
 * buffer's lines from the operand cache. it drops them as the read starts,
 * and again as it ends */
extern Sint32 adxf_ocbi_fg;
extern ADXF_CMD_HSTRY adxf_cmd_hstry[ADXF_CMD_HSTRY_MAX];
extern Uint16 adxf_cmd_ncall[ADXF_CMD_NUM_MAX];
extern Sint32 adxf_hstry_no;

void ADXF_Finish(void);
#endif
