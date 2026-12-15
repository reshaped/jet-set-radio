#ifndef JGR_ARCHIVES_ADXF_H
#define JGR_ARCHIVES_ADXF_H

/* a handle to an open member of a partition. a partition is an AFS archive
 * that ADXF_LoadPartition has loaded under an ID. a member is one of the
 * archive's files, numbered from 0 */
typedef struct adxf_obj ArchiveFile;

/* a handle's states, as ADXF_GetStat returns them. a read that fails leaves 4,
 * which sdk/sofdec/adx_fs.c names ADXF_STAT_ERROR */
enum {
    ADXF_STAT_STOP = 1, /* no read, or a stopped one */
    ADXF_STAT_READING, /* a read under way */
    ADXF_STAT_READEND /* a read that reached its end */
};

/* load the archive name as partition id. ADXF reads the archive's table of
 * members into info. info stays in use until ADXF_Init, ADXF_Finish or the
 * next load of id. the table lists max_members members at most. info needs 24
 * bytes, and 2 more for each member listed. it returns 0, or a negative
 * error */
int ADXF_LoadPartition(int id, char *name, void *info, int max_members);
/* the bytes of info that partition id's table takes, a multiple of 4. the
 * partition must be loaded */
int ADXF_GetPtinfoSize(int id);

/* open a member of a loaded partition, and return its handle. it returns
 * null when all 16 handles are open or the partition's table lists no such
 * member */
ArchiveFile *ADXF_OpenAfs(int partition, int member);
/* stop the handle's read, if one is under way, and free the handle. a null
 * file does nothing */
void ADXF_Close(ArchiveFile *file);

/* the member's size in 2048-byte sectors, and in bytes. ADXF keeps no length
 * for a member but its sectors, so the bytes are the sectors times 2048 */
int ADXF_GetFsizeSct(ArchiveFile *file);
int ADXF_GetFsizeByte(ArchiveFile *file);

/* start reading the member's next sectors into data, and return without
 * waiting. sectors is the most to read. data must be 32-byte aligned, and hold
 * sectors * 2048 bytes even past the member's end. it returns the sectors the
 * read will take, which stop at the member's end, or a negative error. it
 * returns 0 while the handle's last read is still under way */
int ADXF_ReadNw32(ArchiveFile *file, int sectors, void *data);
/* the handle's state: an ADXF_STAT_ value, or 4 after a failed read */
int ADXF_GetStat(ArchiveFile *file);
/* the sectors the handle's read has taken so far */
int ADXF_GetNumReadSct(ArchiveFile *file);

/* forget every partition and every handle. it stops no read */
void ADXF_Finish(void);

#endif
